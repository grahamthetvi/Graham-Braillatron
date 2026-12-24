#include "emboss_steps.h"

#include <string.h>

/*
 * Sides in order round the wheel: blank, 1, 2, 12, 3, 123, 13, 23.
 * Index is the pattern (bit 0 top dot, bit 1 middle, bit 2 bottom).
 */
static const uint8_t face_of_pattern[EMBOSS_STEPS_FACES] = {
    0, /* blank */
    1, /* 1 */
    2, /* 2 */
    3, /* 1 2 */
    4, /* 3 */
    6, /* 1 3 */
    7, /* 2 3 */
    5  /* 1 2 3 */
};

int emboss_steps_face_of(uint8_t pattern)
{
    return face_of_pattern[pattern & 0x07u];
}

int64_t emboss_steps_from_um(int64_t um, const emboss_axis_drive *drive)
{
    int64_t scaled;
    int64_t half;

    if (drive == NULL || drive->rotation_distance_um == 0) {
        return 0;
    }
    scaled = um * (int64_t)drive->full_steps_per_rev * (int64_t)drive->microsteps;
    half = (int64_t)drive->rotation_distance_um / 2;
    return (scaled + (scaled < 0 ? -half : half)) / (int64_t)drive->rotation_distance_um;
}

static void send(emboss_steps *steps, uint8_t socket, int32_t count)
{
    if (steps->emit != NULL && count != 0) {
        steps->emit(steps->user, socket, count);
    }
}

static void move_axis(emboss_steps *steps, uint8_t socket, emboss_axis *axis, int32_t delta_um)
{
    int64_t target;
    int32_t count;

    axis->total_um += delta_um;
    target = emboss_steps_from_um(axis->total_um, &axis->drive);
    count = (int32_t)(target - axis->total_steps);
    axis->total_steps = target;
    send(steps, socket, count);
}

static void steps_travel_x(void *user, int32_t delta_um)
{
    emboss_steps *steps = user;

    move_axis(steps, EMBOSS_STEPS_SOCKET_X, &steps->x, delta_um);
}

static void steps_feed_y(void *user, int32_t delta_um)
{
    emboss_steps *steps = user;

    move_axis(steps, EMBOSS_STEPS_SOCKET_Y, &steps->y, delta_um);
}

static void turn_wheel(emboss_steps *steps, uint8_t socket, int *face, uint8_t pattern)
{
    int target = emboss_steps_face_of(pattern);
    int turn = target - *face;

    if (turn > EMBOSS_STEPS_FACES / 2) {
        turn -= EMBOSS_STEPS_FACES;
    } else if (turn < -EMBOSS_STEPS_FACES / 2) {
        turn += EMBOSS_STEPS_FACES;
    }
    *face = target;
    send(steps, socket, turn * EMBOSS_STEPS_PER_FACE);
}

void emboss_steps_turn_wheels(emboss_steps *steps, uint8_t left, uint8_t right)
{
    turn_wheel(steps, EMBOSS_STEPS_SOCKET_WHEEL_A, &steps->face_a, left);
    turn_wheel(steps, EMBOSS_STEPS_SOCKET_WHEEL_B, &steps->face_b, right);
}

static void steps_press(void *user, uint8_t left, uint8_t right, int32_t x_um)
{
    emboss_steps *steps = user;

    (void)x_um;
    emboss_steps_turn_wheels(steps, left, right);
    send(steps, EMBOSS_STEPS_SOCKET_PRESS, EMBOSS_STEPS_PRESS_TURN);
}

void emboss_steps_init(emboss_steps *steps, const emboss_axis_drive *x_drive,
                       const emboss_axis_drive *y_drive,
                       void (*emit)(void *user, uint8_t socket, int32_t steps), void *user)
{
    if (steps == NULL) {
        return;
    }
    memset(steps, 0, sizeof *steps);
    if (x_drive != NULL) {
        steps->x.drive = *x_drive;
    }
    if (y_drive != NULL) {
        steps->y.drive = *y_drive;
    }
    steps->emit = emit;
    steps->user = user;
}

void emboss_steps_homed(emboss_steps *steps)
{
    if (steps == NULL) {
        return;
    }
    steps->face_a = 0;
    steps->face_b = 0;
    steps->x.total_um = 0;
    steps->x.total_steps = 0;
}

void emboss_steps_as_motor(emboss_steps *steps, emboss_motor *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    if (steps == NULL) {
        return;
    }
    out->user = steps;
    out->press = steps_press;
    out->travel_x = steps_travel_x;
    out->feed_y = steps_feed_y;
}
