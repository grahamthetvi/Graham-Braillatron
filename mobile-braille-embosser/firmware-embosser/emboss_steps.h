/*
 * Host-testable step list for the twin-wheel head. No ESP-IDF, no STM32 HAL.
 * A socket is the M number printed on the FYSETC Spider V2.3.
 *
 *   3  X carriage
 *   4  Y tractor feed
 *   5  wheel A, dots 1, 2, 3
 *   6  wheel B, dots 4, 5, 6
 *   7  press
 *
 * Which way counts as positive on each motor is settled on the bench, with the
 * driver's direction setting.
 */

#ifndef EMBOSS_STEPS_H
#define EMBOSS_STEPS_H

#include "emboss_pipeline.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EMBOSS_STEPS_SOCKET_X 3u
#define EMBOSS_STEPS_SOCKET_Y 4u
#define EMBOSS_STEPS_SOCKET_WHEEL_A 5u
#define EMBOSS_STEPS_SOCKET_WHEEL_B 6u
#define EMBOSS_STEPS_SOCKET_PRESS 7u

#define EMBOSS_STEPS_FULL_STEPS_PER_REV 200u
#define EMBOSS_STEPS_MICROSTEPS 16u
#define EMBOSS_STEPS_X_ROTATION_UM 40000u
#if EMBOSSER_VERSION == 2
#define EMBOSS_STEPS_Y_ROTATION_UM 31750u /* from the 3D model; measure it */
#else
#define EMBOSS_STEPS_Y_ROTATION_UM 127000u /* the motor drives the shaft directly; UNMEASURED */
#endif

#define EMBOSS_STEPS_FACES 8
#define EMBOSS_STEPS_PER_FACE \
    ((int32_t)(EMBOSS_STEPS_FULL_STEPS_PER_REV * EMBOSS_STEPS_MICROSTEPS / EMBOSS_STEPS_FACES))
#define EMBOSS_STEPS_PRESS_TURN \
    ((int32_t)(EMBOSS_STEPS_FULL_STEPS_PER_REV * EMBOSS_STEPS_MICROSTEPS))

typedef struct emboss_axis_drive {
    uint32_t rotation_distance_um;
    uint32_t full_steps_per_rev;
    uint32_t microsteps;
} emboss_axis_drive;

/*
 * Travel is added up in micrometres and the step target is worked out from the
 * total, so a line that is not a whole number of steps never builds up an
 * error. 10 mm on the tractor is 251.97 steps, or 1007.87 on version 2.
 */
typedef struct emboss_axis {
    emboss_axis_drive drive;
    int64_t total_um;
    int64_t total_steps;
} emboss_axis;

typedef struct emboss_steps {
    emboss_axis x;
    emboss_axis y;
    int face_a;
    int face_b;
    void *user;
    void (*emit)(void *user, uint8_t socket, int32_t steps);
} emboss_steps;

/* Nearest whole step to an absolute distance. Zero if the drive cannot step. */
int64_t emboss_steps_from_um(int64_t um, const emboss_axis_drive *drive);

/* Side of the wheel, 0..7, that carries column pattern 0..7. */
int emboss_steps_face_of(uint8_t pattern);

void emboss_steps_init(emboss_steps *steps, const emboss_axis_drive *x_drive,
                       const emboss_axis_drive *y_drive,
                       void (*emit)(void *user, uint8_t socket, int32_t steps), void *user);

/* Call when homing has finished: wheels on the blank side, carriage at X = 0. */
void emboss_steps_homed(emboss_steps *steps);

/* Turn both wheels the short way to these column patterns, without a press. */
void emboss_steps_turn_wheels(emboss_steps *steps, uint8_t left, uint8_t right);

/*
 * Fills travel_x, feed_y, and press. set_enable and home stay NULL. The board
 * must supply both, and its home has to call emboss_steps_homed.
 */
void emboss_steps_as_motor(emboss_steps *steps, emboss_motor *out);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_STEPS_H */
