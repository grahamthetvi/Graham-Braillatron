/*
 * Sets up a TMC2209 motor driver over its one serial wire. The driver forgets
 * everything when motor power goes, so this runs again each time it returns.
 *
 * Register numbers and bit places were checked against Klipper's tmc2208.py and
 * tmc2209.py, which run on this board. No code was copied.
 */

#ifndef EMBOSS_TMC2209_H
#define EMBOSS_TMC2209_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TMC2209_WRITE_BYTES 8u
#define TMC2209_READ_BYTES 4u
#define TMC2209_REPLY_BYTES 8u

typedef struct emboss_driver_setup {
    uint16_t run_ma;    /* RMS */
    uint16_t hold_ma;
    uint16_t sense_mohm; /* read it off the driver: R110 is 110 */
    int reverse;        /* set on the bench if the motor turns the wrong way */
} emboss_driver_setup;

typedef struct tmc2209_link {
    void *user;
    /* Send, then read want bytes. Zero if they did not come. */
    int (*exchange)(void *user, const uint8_t *data, size_t len, uint8_t *reply, size_t want);
} tmc2209_link;

uint8_t tmc2209_crc(const uint8_t *data, size_t len);
void tmc2209_write_frame(uint8_t frame[TMC2209_WRITE_BYTES], uint8_t reg, uint32_t value);
void tmc2209_read_frame(uint8_t frame[TMC2209_READ_BYTES], uint8_t reg);
/* Zero if the reply is damaged or is for another register. */
int tmc2209_reply(const uint8_t reply[TMC2209_REPLY_BYTES], uint8_t reg, uint32_t *value);

/* Current setting, 0 to 31. low_range is what the driver calls vsense. */
int tmc2209_current(uint32_t ma, uint32_t sense_mohm, int low_range);
/* What that setting really gives, in mA. */
uint32_t tmc2209_current_ma(int setting, uint32_t sense_mohm, int low_range);

int tmc2209_read(const tmc2209_link *link, uint8_t reg, uint32_t *value);
/* 16 microsteps, SpreadCycle, and the currents. Zero unless the driver
 * confirms that it took every setting. */
int tmc2209_setup(const tmc2209_link *link, const emboss_driver_setup *setup);
int tmc2209_set_hold(const tmc2209_link *link, const emboss_driver_setup *setup, uint32_t hold_ma);
/* Zero if it lost its settings, overheated, has a short, or does not answer. */
int tmc2209_healthy(const tmc2209_link *link);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_TMC2209_H */
