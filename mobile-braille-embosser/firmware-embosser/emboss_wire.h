/*
 * The one-wire serial link to a TMC2209 driver, for version 3's board, the
 * FYSETC Spider V3.0. Host-testable: the board supplies the pin and the clock.
 *
 * That board runs the drivers' logic at 5 V, and the wire goes straight to the
 * chip through 100 ohms. The chip takes 5 V on these pins only while its own
 * pull-up is off (ST's DS10693, "General operating conditions", note 7). So the
 * pull-up stays off, and the chip drives the wire high whenever it is not
 * listening, because the driver needs a quiet wire to be high.
 *
 * Nothing holds the wire while the driver gets ready to answer, and some driver
 * boards pull it down. So a wire that only sags low must not count as an answer.
 */

#ifndef EMBOSS_WIRE_H
#define EMBOSS_WIRE_H

#include "emboss_motion.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EMBOSS_WIRE_BIT (25u * EMBOSS_TICKS_PER_US) /* 40000 baud, as Klipper uses */

/*
 * ticks    the step clock.
 * drive    drive the wire high or low.
 * listen   stop driving it, with no pull-up and no pull-down.
 * read     nonzero if the wire is high.
 */
typedef struct emboss_wire {
    void *user;
    uint32_t (*ticks)(void *user);
    void (*drive)(void *user, int high);
    void (*listen)(void *user);
    int (*read)(void *user);
} emboss_wire;

/*
 * Sends len bytes, then waits for want bytes. Nonzero if they all came. The wire
 * is driven high when it returns, and never while the driver may be driving it.
 */
int emboss_wire_exchange(const emboss_wire *wire, const uint8_t *data, size_t len, uint8_t *reply,
                         size_t want);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_WIRE_H */
