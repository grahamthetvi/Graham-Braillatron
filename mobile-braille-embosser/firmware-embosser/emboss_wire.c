#include "emboss_wire.h"

#define PATIENCE (200u * EMBOSS_WIRE_BIT) /* longest wait for a byte to start */

/*
 * From the middle of the last stop bit. The driver lets go of the wire four bits
 * after that stop bit ends (TMC2209 data sheet, 4.3). Driving it sooner would
 * put the chip's 3.3 V against the driver's 5 V.
 */
#define LET_GO (6u * EMBOSS_WIRE_BIT)

static void wait_until(const emboss_wire *wire, uint32_t tick)
{
    while ((int32_t)(tick - wire->ticks(wire->user)) > 0) {
    }
}

/* Zero if the wire has not gone to this level in time. */
static int wait_for(const emboss_wire *wire, int high, uint32_t start)
{
    while ((wire->read(wire->user) != 0) != high) {
        if (wire->ticks(wire->user) - start > PATIENCE) {
            return 0;
        }
    }
    return 1;
}

/*
 * Waits for a byte and gives the tick in the middle of its start bit. Every
 * answer begins with 0x05, so its start bit is low for one bit and then the wire
 * goes high. A wire that has only sagged stays low, and the wait goes on.
 */
static int find_start(const emboss_wire *wire, int first, uint32_t *middle)
{
    uint32_t start = wire->ticks(wire->user);

    for (;;) {
        if (!wait_for(wire, 1, start) || !wait_for(wire, 0, start)) {
            return 0;
        }
        *middle = wire->ticks(wire->user) + EMBOSS_WIRE_BIT / 2;
        if (!first) {
            return 1;
        }
        wait_until(wire, *middle);
        if (wire->read(wire->user)) {
            continue; /* too short for a start bit */
        }
        wait_until(wire, *middle + EMBOSS_WIRE_BIT);
        if (wire->read(wire->user)) {
            return 1;
        }
    }
}

static int receive(const emboss_wire *wire, int first, uint8_t *byte)
{
    uint32_t at;
    uint32_t bits = 0;
    int i;

    if (!find_start(wire, first, &at)) {
        return 0;
    }
    if (first) {
        bits = 2; /* the start bit and the first bit have been seen */
        at += 2 * EMBOSS_WIRE_BIT;
    }
    for (i = first ? 2 : 0; i < 10; i++) { /* start, 8 bits, stop */
        wait_until(wire, at);
        bits |= (uint32_t)(wire->read(wire->user) != 0) << i;
        at += EMBOSS_WIRE_BIT;
    }
    *byte = (uint8_t)(bits >> 1);
    return (bits & 0x201u) == 0x200u;
}

int emboss_wire_exchange(const emboss_wire *wire, const uint8_t *data, size_t len, uint8_t *reply,
                         size_t want)
{
    uint32_t at;
    size_t i;
    int bit;
    int ok = 1;

    wire->drive(wire->user, 1);
    at = wire->ticks(wire->user) + 4 * EMBOSS_WIRE_BIT;
    for (i = 0; i < len; i++) {
        uint32_t bits = ((uint32_t)data[i] << 1) | 0x200u;

        for (bit = 0; bit < 10; bit++) {
            wait_until(wire, at);
            wire->drive(wire->user, (int)((bits >> bit) & 1u));
            at += EMBOSS_WIRE_BIT;
        }
    }
    wait_until(wire, at);
    if (want == 0) {
        return 1; /* the wire is already high, from the last stop bit */
    }

    wire->listen(wire->user);
    for (i = 0; i < want && ok; i++) {
        ok = receive(wire, i == 0, &reply[i]);
    }
    at = wire->ticks(wire->user) + LET_GO;
    if (!ok) {
        at += (uint32_t)want * 10u * EMBOSS_WIRE_BIT; /* the rest may still be coming */
    }
    wait_until(wire, at);
    wire->drive(wire->user, 1);
    return ok;
}
