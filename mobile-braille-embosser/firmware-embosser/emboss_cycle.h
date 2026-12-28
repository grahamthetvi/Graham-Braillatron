/*
 * Times the carriage, wheels, press, and paper together, and checks the
 * sensors. It sits between emboss_pipeline (what to press) and the board's step
 * pulses (not written yet). Host-testable: no STM32 HAL, no ESP-IDF.
 *
 * "The pins are clear" means that the press is out of the way. In version 2 the
 * pins rise into the paper. In version 3 the die comes down onto them.
 *
 * One stop:
 *
 *   pins clear            carriage and both wheels start together, and the
 *                         press starts crossing the clear part of its turn
 *   moves done + settle   the pins leave the clear part and enter the paper
 *   pins clear again      the next stop may start
 *
 * The press is slow while it waits for the carriage and fast while the pins are
 * in the paper. A press that turns at one steady speed has to run its whole
 * turn at the pace of the carriage, which costs about 40 % more time per line.
 *
 * End of a line: the carriage returns while both wheels turn to their blank
 * side. Their zeros are checked, and then the paper feeds. On version 3 the
 * wheels are checked one at a time, by turning each past the shared sensor. A missed step cannot
 * carry on into the next line.
 *
 * Any disagreement with a sensor is fault motion. The pipeline then ejects the
 * sheet and the whole page is printed again.
 */

#ifndef EMBOSS_CYCLE_H
#define EMBOSS_CYCLE_H

#include "emboss_pipeline.h"
#include "emboss_steps.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * What the board has to supply. Every pointer is required except set_enable.
 *
 * now_us      microseconds since power-up.
 * wait        let a little time pass (well under 1 ms) and look after the link,
 *             the heartbeat, and the motor supply. A stop found there goes to
 *             the pipeline as usual, which is how a wait ends early.
 * move        start a move and return at once. Speed rises and falls at accel
 *             and never passes speed.
 * busy        nonzero while that socket is still moving.
 * press       start one turn of the press and return at once. The pins must
 *             leave the clear part of the turn after clear_us, and be clear
 *             again stroke_us later. Then the press slows and parks at the
 *             bottom, unless press is called again first.
 * pins_clear  nonzero only when the sensor sees light through the wide notch in
 *             the press disc. An unplugged sensor must read zero.
 * wheel_blank nonzero when that wheel's sensor sees the notch for its blank side.
 *             On version 3 both wheels share a sensor. It sees a magnet as it goes
 *             past, and nothing while the wheels rest on any side.
 * check_wheel version 3 only. Turns one wheel from blank past its magnet and
 *             back. Zero if the magnet was not where homing found it.
 * home_trip   nonzero if the carriage switch closed during the last homing or
 *             the last move toward home. Writes the carriage position at which
 *             it closed, counted in steps sent.
 * home        press down, THEN wheels, THEN carriage. Nonzero when every sensor
 *             was found. It leaves the wheels blank, X = 0, and the press parked.
 * set_enable  zero must also drop every move that has been started.
 */
typedef struct emboss_board {
    void *user;
    uint64_t (*now_us)(void *user);
    void (*wait)(void *user);
    void (*move)(void *user, uint8_t socket, int32_t steps, uint32_t accel, uint32_t speed);
    int (*busy)(void *user, uint8_t socket);
    void (*press)(void *user, uint32_t clear_us, uint32_t stroke_us);
    int (*pins_clear)(void *user);
    int (*wheel_blank)(void *user, uint8_t socket);
#if EMBOSSER_VERSION >= 3
    int (*check_wheel)(void *user, uint8_t socket, uint32_t accel, uint32_t speed);
#endif
    int (*home_trip)(void *user, int32_t *x_um);
    int (*home)(void *user);
    void (*set_enable)(void *user, int enabled);
} emboss_board;

/* Accelerations are steps/s/s and speeds are steps/s, at 16 microsteps. */
typedef struct emboss_cycle_timing {
    uint32_t x_accel;
    uint32_t x_speed;
    uint32_t y_accel;
    uint32_t y_speed;
    uint32_t wheel_accel;
    uint32_t wheel_speed;
    uint32_t settle_us;    /* for the carriage, wheels, and paper to stop shaking */
    uint32_t min_clear_us; /* quickest the press can cross the clear part */
    uint32_t stroke_us;    /* from leaving the clear part to clear again */
    uint32_t late_us;      /* how late a sensor or a move may be */
    int32_t home_slack_um; /* how far the carriage switch may wander */
} emboss_cycle_timing;

/*
 * Design figures for a 24 V supply, a 40 mm carriage motor, and a 1.25 kg head.
 * They come from mechanical/analysis/head_analysis.py, not from a machine.
 * Start slower than this on the bench.
 * That was version 2. None of them has been worked out or measured for version 3.
 */
extern const emboss_cycle_timing emboss_cycle_design;

typedef struct emboss_cycle {
    emboss_pipeline *pipeline;
    emboss_board board;
    emboss_cycle_timing timing;
    emboss_steps steps;
    emboss_motor step_list; /* the moves emboss_steps works out */
    int32_t pending[EMBOSS_STEPS_SOCKET_PRESS + 1];
    uint64_t rest_us;    /* when the carriage and paper last stopped */
    int32_t home_ref_um; /* where the carriage switch closed while homing */
} emboss_cycle;

/* Time for a move that starts and ends at rest. */
uint32_t emboss_cycle_move_us(int32_t steps, uint32_t accel, uint32_t speed);

/*
 * Call this, then emboss_cycle_as_motor, then emboss_pipeline_init with that
 * motor and the same pipeline.
 */
void emboss_cycle_init(emboss_cycle *cycle, emboss_pipeline *pipeline, const emboss_board *board,
                       const emboss_cycle_timing *timing, const emboss_axis_drive *x_drive,
                       const emboss_axis_drive *y_drive);
void emboss_cycle_as_motor(emboss_cycle *cycle, emboss_motor *out);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_CYCLE_H */
