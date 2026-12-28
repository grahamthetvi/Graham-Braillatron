#include "emboss_tmc2209.h"

#include "embosser_head.h"

#define REG_GCONF 0x00u
#define REG_GSTAT 0x01u
#define REG_IFCNT 0x02u
#define REG_SLAVECONF 0x03u
#define REG_IHOLD_IRUN 0x10u
#define REG_TPOWERDOWN 0x11u
#define REG_CHOPCONF 0x6Cu
#define REG_DRV_STATUS 0x6Fu

/* Serial wire on, 16 microsteps from CHOPCONF, step filter, SpreadCycle. */
#define GCONF_VALUE ((1u << 2) | (1u << 6) | (1u << 7) | (1u << 8))
#define GCONF_REVERSE (1u << 3)
/* toff 3, hstrt 5, hend 0, tbl 2, 16 microsteps smoothed to 256 */
#define CHOPCONF_VALUE (3u | (5u << 4) | (2u << 15) | (4u << 24) | (1u << 28))
#define CHOPCONF_LOW_RANGE (1u << 17)

/*
 * A motor that has been still for 0.4 s (TPOWERDOWN) goes down to its holding
 * current in small stages, each this many times 22 ms. With 8, the feed motor
 * takes nearly 3 s to get there, which is most of a line. With 1 it takes 0.7 s.
 */
#if EMBOSSER_VERSION == 2
#define HOLD_STAGE 8u
#else
#define HOLD_STAGE 1u
#endif

#define TRIES 3

uint8_t tmc2209_crc(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    size_t i;
    int bit;

    for (i = 0; i < len; i++) {
        uint8_t byte = data[i];

        for (bit = 0; bit < 8; bit++) {
            int flip = ((crc >> 7) ^ (byte & 1u)) != 0;

            crc = (uint8_t)(crc << 1);
            if (flip) {
                crc ^= 0x07u;
            }
            byte >>= 1;
        }
    }
    return crc;
}

void tmc2209_write_frame(uint8_t frame[TMC2209_WRITE_BYTES], uint8_t reg, uint32_t value)
{
    frame[0] = 0x05u;
    frame[1] = 0x00u; /* each driver has its own wire, so all are number 0 */
    frame[2] = (uint8_t)(reg | 0x80u);
    frame[3] = (uint8_t)(value >> 24);
    frame[4] = (uint8_t)(value >> 16);
    frame[5] = (uint8_t)(value >> 8);
    frame[6] = (uint8_t)value;
    frame[7] = tmc2209_crc(frame, 7);
}

void tmc2209_read_frame(uint8_t frame[TMC2209_READ_BYTES], uint8_t reg)
{
    frame[0] = 0x05u;
    frame[1] = 0x00u;
    frame[2] = reg;
    frame[3] = tmc2209_crc(frame, 3);
}

int tmc2209_reply(const uint8_t reply[TMC2209_REPLY_BYTES], uint8_t reg, uint32_t *value)
{
    if ((reply[0] & 0x0Fu) != 0x05u || reply[1] != 0xFFu || reply[2] != reg ||
        reply[7] != tmc2209_crc(reply, 7)) {
        return 0;
    }
    *value = ((uint32_t)reply[3] << 24) | ((uint32_t)reply[4] << 16) |
             ((uint32_t)reply[5] << 8) | reply[6];
    return 1;
}

/* Full scale in mV, times 1000 over root 2, so currents come out as RMS. */
static uint32_t full_scale(int low_range)
{
    return low_range ? 127279u : 226274u; /* 180 mV and 320 mV */
}

uint32_t tmc2209_current_ma(int setting, uint32_t sense_mohm, int low_range)
{
    return (uint32_t)(setting + 1) * full_scale(low_range) / (32u * (sense_mohm + 20u));
}

/* Rounds down, so a motor never gets more than it was meant to. */
int tmc2209_current(uint32_t ma, uint32_t sense_mohm, int low_range)
{
    int setting = 31;

    while (setting > 0 && tmc2209_current_ma(setting, sense_mohm, low_range) > ma) {
        setting--;
    }
    return setting;
}

int tmc2209_read(const tmc2209_link *link, uint8_t reg, uint32_t *value)
{
    uint8_t frame[TMC2209_READ_BYTES];
    uint8_t reply[TMC2209_REPLY_BYTES];
    int i;

    tmc2209_read_frame(frame, reg);
    for (i = 0; i < TRIES; i++) {
        if (link->exchange(link->user, frame, sizeof frame, reply, sizeof reply) &&
            tmc2209_reply(reply, reg, value)) {
            return 1;
        }
    }
    return 0;
}

/* The driver counts the writes it accepts. That is how a lost one shows. */
static int write_checked(const tmc2209_link *link, uint8_t reg, uint32_t value)
{
    uint8_t frame[TMC2209_WRITE_BYTES];
    uint32_t before;
    uint32_t after;
    int i;

    tmc2209_write_frame(frame, reg, value);
    for (i = 0; i < TRIES; i++) {
        if (!tmc2209_read(link, REG_IFCNT, &before)) {
            return 0;
        }
        (void)link->exchange(link->user, frame, sizeof frame, NULL, 0);
        if (!tmc2209_read(link, REG_IFCNT, &after)) {
            return 0;
        }
        if (((after - before) & 0xFFu) == 1u) {
            return 1;
        }
    }
    return 0;
}

/* The fine range if the current fits in it. */
static int low_range(const emboss_driver_setup *setup)
{
    return tmc2209_current_ma(31, setup->sense_mohm, 1) >= setup->run_ma;
}

int tmc2209_set_hold(const tmc2209_link *link, const emboss_driver_setup *setup, uint32_t hold_ma)
{
    int low = low_range(setup);
    uint32_t run = (uint32_t)tmc2209_current(setup->run_ma, setup->sense_mohm, low);
    uint32_t hold = (uint32_t)tmc2209_current(hold_ma, setup->sense_mohm, low);

    return write_checked(link, REG_IHOLD_IRUN, hold | (run << 8) | (HOLD_STAGE << 16));
}

int tmc2209_setup(const tmc2209_link *link, const emboss_driver_setup *setup)
{
    uint32_t gconf = GCONF_VALUE | (setup->reverse ? GCONF_REVERSE : 0u);
    uint32_t chopconf = CHOPCONF_VALUE | (low_range(setup) ? CHOPCONF_LOW_RANGE : 0u);
    uint32_t read = 0;

    return write_checked(link, REG_SLAVECONF, 2u << 8) && write_checked(link, REG_GCONF, gconf) &&
           write_checked(link, REG_CHOPCONF, chopconf) &&
           tmc2209_set_hold(link, setup, setup->hold_ma) &&
           write_checked(link, REG_TPOWERDOWN, 20u) && /* hold after 0.4 s still */
           write_checked(link, REG_GSTAT, 7u) &&       /* so a later reset shows */
           tmc2209_read(link, REG_GCONF, &read) && (read & 0x3FFu) == gconf &&
           tmc2209_read(link, REG_CHOPCONF, &read) && read == chopconf && tmc2209_healthy(link);
}

int tmc2209_healthy(const tmc2209_link *link)
{
    uint32_t gstat;
    uint32_t status;

    /* Bits 1 to 5: too hot, or a short. Bit 0 is only a warning. */
    return tmc2209_read(link, REG_GSTAT, &gstat) && (gstat & 7u) == 0 &&
           tmc2209_read(link, REG_DRV_STATUS, &status) && (status & 0x3Eu) == 0;
}
