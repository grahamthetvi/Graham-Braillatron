#include "emboss_cycle.h"

#include <string.h>

#define MASK(socket) (1u << (socket))
#define ALL_MOVES                                                          \
    (MASK(EMBOSS_STEPS_SOCKET_X) | MASK(EMBOSS_STEPS_SOCKET_Y) |           \
     MASK(EMBOSS_STEPS_SOCKET_WHEEL_A) | MASK(EMBOSS_STEPS_SOCKET_WHEEL_B))

/*
 * UNMEASURED on version 3. These were worked out for version 2, with its lighter
 * wheels on belts and its heavier head. They only hold the place until the bench
 * gives real ones. The paper's two are a quarter of version 2's, because a step
 * moves it four times as far, so the paper itself moves the same way.
 */
const emboss_cycle_timing emboss_cycle_design = {
    .x_accel = 1120000,    /* 14 m/s/s, one 6 mm cell in 41 ms */
    .x_speed = 48000,      /* 0.6 m/s */
#if EMBOSSER_VERSION == 2
    .y_accel = 400000,     /* one line in 0.1 s */
    .y_speed = 20000,      /* about 0.2 m/s */
#else
    .y_accel = 100000,     /* one line in 0.1 s */
    .y_speed = 5000,       /* about 0.2 m/s */
#endif
    .wheel_accel = 4000000, /* half a turn in 40 ms */
    .wheel_speed = 80000,
    .settle_us = 20000,
    .min_clear_us = 34000, /* 40 % of a turn at 12 turns/s */
#if EMBOSSER_VERSION == 2
    .stroke_us = 50000,    /* 60 % of a turn at 12 turns/s */
#else
    .stroke_us = 55000,    /* 66 %, because the die-up sensor lets go sooner */
#endif
    .late_us = 20000,
    .home_slack_um = 400   /* a slipped stepper jumps at least 800 */
};

static uint64_t root(uint64_t n)
{
    uint64_t low = 0;
    uint64_t high = 0xFFFFFFFFu;

    while (low < high) {
        uint64_t mid = low + (high - low + 1) / 2;

        if (mid * mid <= n) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    return low;
}

uint32_t emboss_cycle_move_us(int32_t steps, uint32_t accel, uint32_t speed)
{
    uint64_t n = steps < 0 ? (uint64_t)(-(int64_t)steps) : (uint64_t)steps;

    if (n == 0 || accel == 0 || speed == 0) {
        return 0;
    }
    if (n * accel <= (uint64_t)speed * speed) {
        return (uint32_t)root(4u * n * 1000000u / accel * 1000000u);
    }
    return (uint32_t)(n * 1000000u / speed + (uint64_t)speed * 1000000u / accel);
}

static int stopped(const emboss_cycle *cycle)
{
    return emboss_pipeline_state(cycle->pipeline) == BRAILLATRON_JOB_FAULT ||
           !emboss_pipeline_motors_enabled(cycle->pipeline);
}

static void motion_fault(emboss_cycle *cycle)
{
    if (!stopped(cycle)) {
        emboss_pipeline_fault(cycle->pipeline, BRAILLATRON_PRINT_FAULT_MOTION);
    }
}

static uint64_t now(emboss_cycle *cycle)
{
    return cycle->board.now_us(cycle->board.user);
}

static int pins_clear(emboss_cycle *cycle)
{
    return cycle->board.pins_clear(cycle->board.user) != 0;
}

static int busy(emboss_cycle *cycle, unsigned sockets)
{
    uint8_t socket;

    for (socket = 0; socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        if ((sockets & MASK(socket)) != 0 && cycle->board.busy(cycle->board.user, socket)) {
            return 1;
        }
    }
    return 0;
}

/* emboss_steps works out the counts. Hold them until everything can start. */
static void hold_steps(void *user, uint8_t socket, int32_t steps)
{
    emboss_cycle *cycle = user;

    if (socket <= EMBOSS_STEPS_SOCKET_PRESS) {
        cycle->pending[socket] += steps;
    }
}

static uint32_t start_move(emboss_cycle *cycle, uint8_t socket, uint32_t accel, uint32_t speed)
{
    int32_t steps = cycle->pending[socket];

    cycle->pending[socket] = 0;
    if (steps == 0) {
        return 0;
    }
    cycle->board.move(cycle->board.user, socket, steps, accel, speed);
    return emboss_cycle_move_us(steps, accel, speed);
}

static uint32_t start_wheels(emboss_cycle *cycle)
{
    uint32_t a = start_move(cycle, EMBOSS_STEPS_SOCKET_WHEEL_A, cycle->timing.wheel_accel,
                            cycle->timing.wheel_speed);
    uint32_t b = start_move(cycle, EMBOSS_STEPS_SOCKET_WHEEL_B, cycle->timing.wheel_accel,
                            cycle->timing.wheel_speed);

    return a > b ? a : b;
}

/* Zero, after a fault, if a wheel's sensor disagrees with the side it is on. */
static int wheels_agree(emboss_cycle *cycle)
{
    int a = cycle->board.wheel_blank(cycle->board.user, EMBOSS_STEPS_SOCKET_WHEEL_A) != 0;
    int b = cycle->board.wheel_blank(cycle->board.user, EMBOSS_STEPS_SOCKET_WHEEL_B) != 0;

#if EMBOSSER_VERSION == 2
    if (a == (cycle->steps.face_a == 0) && b == (cycle->steps.face_b == 0)) {
#else
    if (!a && !b) { /* no magnet rests near the sensor. check_wheels does the real check */
#endif
        return 1;
    }
    motion_fault(cycle);
    return 0;
}

/* Wait for the pins to be out of the paper. Zero if they never are. */
static int wait_clear(emboss_cycle *cycle, uint32_t limit_us)
{
    uint64_t start = now(cycle);

    while (!pins_clear(cycle)) {
        if (now(cycle) - start > limit_us) {
            motion_fault(cycle);
        }
        if (stopped(cycle)) {
            return 0;
        }
        cycle->board.wait(cycle->board.user);
        if (stopped(cycle)) {
            return 0;
        }
    }
    return 1;
}

static void cycle_press(void *user, uint8_t left, uint8_t right, int32_t x_um)
{
    emboss_cycle *cycle = user;
    const emboss_cycle_timing *timing = &cycle->timing;
    uint64_t start;
    uint64_t moved;
    uint64_t ready;
    uint32_t clear_us;
    uint32_t move_us;
    uint32_t wheel_us;
    int checked = 0;

    (void)x_um;
    if (stopped(cycle) || !wait_clear(cycle, timing->late_us)) {
        return;
    }
    emboss_steps_turn_wheels(&cycle->steps, left, right);
    start = now(cycle);
    move_us = start_move(cycle, EMBOSS_STEPS_SOCKET_X, timing->x_accel, timing->x_speed);
    wheel_us = start_wheels(cycle);
    if (wheel_us > move_us) {
        move_us = wheel_us;
    }
    moved = start + move_us;
    if (move_us == 0 && cycle->rest_us < start) {
        moved = cycle->rest_us; /* nothing moved, so it may have settled already */
    }
    ready = moved + timing->settle_us;
    clear_us = ready > start ? (uint32_t)(ready - start) : 0;
    if (clear_us < timing->min_clear_us) {
        clear_us = timing->min_clear_us;
    }
    cycle->board.press(cycle->board.user, clear_us, timing->stroke_us);

    while (pins_clear(cycle)) {
        if (!checked && !busy(cycle, ALL_MOVES)) {
            checked = 1;
            if (!wheels_agree(cycle)) {
                return;
            }
        }
        if (now(cycle) > start + clear_us + timing->late_us) {
            motion_fault(cycle); /* the press did not rise */
            return;
        }
        cycle->board.wait(cycle->board.user);
        if (stopped(cycle)) {
            return;
        }
    }
    /* The pins are on their way into the paper. Everything else must be still. */
    if (!checked || busy(cycle, ALL_MOVES) || now(cycle) + timing->settle_us / 2 < ready) {
        motion_fault(cycle);
        return;
    }
    start = now(cycle);
    if (!wait_clear(cycle, timing->stroke_us + timing->late_us)) {
        return;
    }
    if (now(cycle) - start < timing->stroke_us / 2) {
        motion_fault(cycle); /* a loose wire, not a press */
        return;
    }
    cycle->rest_us = moved;
}

/* Held until the next press or feed, so the moves can run together. */
static void cycle_travel_x(void *user, int32_t delta_um)
{
    emboss_cycle *cycle = user;

    cycle->step_list.travel_x(cycle->step_list.user, delta_um);
}

/* Back at the margin, the switch must have closed where it did while homing. */
static int carriage_agrees(emboss_cycle *cycle)
{
    int32_t trip_um = 0;
    int32_t error_um;

    if (cycle->board.home_trip(cycle->board.user, &trip_um)) {
        error_um = trip_um - cycle->home_ref_um;
        if (error_um <= cycle->timing.home_slack_um && error_um >= -cycle->timing.home_slack_um) {
            return 1;
        }
    }
    motion_fault(cycle);
    return 0;
}

/* Wait out moves that take move_us, with the pins clear all the while. */
static int finish_moves(emboss_cycle *cycle, uint32_t move_us)
{
    uint64_t start = now(cycle);

    while (busy(cycle, ALL_MOVES)) {
        if (!pins_clear(cycle) || now(cycle) > start + move_us + cycle->timing.late_us) {
            motion_fault(cycle);
            return 0;
        }
        cycle->board.wait(cycle->board.user);
        if (stopped(cycle)) {
            return 0;
        }
    }
    cycle->rest_us = now(cycle);
    return 1;
}

#if EMBOSSER_VERSION >= 3
/* Both wheels are on their way to blank. Then each in turn shows its magnet. */
static int check_wheels(emboss_cycle *cycle, uint32_t move_us)
{
    const emboss_cycle_timing *timing = &cycle->timing;
    uint64_t start = now(cycle);

    while (busy(cycle, MASK(EMBOSS_STEPS_SOCKET_WHEEL_A) | MASK(EMBOSS_STEPS_SOCKET_WHEEL_B))) {
        if (!pins_clear(cycle) || now(cycle) > start + move_us + timing->late_us) {
            motion_fault(cycle);
            return 0;
        }
        cycle->board.wait(cycle->board.user);
        if (stopped(cycle)) {
            return 0;
        }
    }
    if (cycle->board.check_wheel(cycle->board.user, EMBOSS_STEPS_SOCKET_WHEEL_A,
                                 timing->wheel_accel, timing->wheel_speed) &&
        cycle->board.check_wheel(cycle->board.user, EMBOSS_STEPS_SOCKET_WHEEL_B,
                                 timing->wheel_accel, timing->wheel_speed)) {
        return 1;
    }
    motion_fault(cycle);
    return 0;
}
#endif

/*
 * The end of a line: carriage and wheels go back to zero together, the zeros
 * are checked, and only then does the paper feed. A fault here leaves the paper
 * where the pipeline thinks it is, so the spoiled sheet is ejected exactly.
 * Feeding during the return would save 0.1 s and lose that.
 */
static void cycle_feed_y(void *user, int32_t delta_um)
{
    emboss_cycle *cycle = user;
    const emboss_cycle_timing *timing = &cycle->timing;
    uint32_t back_us;
    uint32_t wheel_us;
    int returning;

    if (stopped(cycle) || !wait_clear(cycle, timing->late_us)) {
        return;
    }
    emboss_steps_turn_wheels(&cycle->steps, 0, 0);
    returning = cycle->pending[EMBOSS_STEPS_SOCKET_X] < 0 && cycle->steps.x.total_steps == 0;
    back_us = start_move(cycle, EMBOSS_STEPS_SOCKET_X, timing->x_accel, timing->x_speed);
    wheel_us = start_wheels(cycle);
#if EMBOSSER_VERSION >= 3
    if (!check_wheels(cycle, wheel_us)) {
        return;
    }
#endif
    if (!finish_moves(cycle, wheel_us > back_us ? wheel_us : back_us) || !wheels_agree(cycle)) {
        return;
    }
    if (returning && !carriage_agrees(cycle)) {
        return;
    }
    cycle->step_list.feed_y(cycle->step_list.user, delta_um);
    (void)finish_moves(cycle, start_move(cycle, EMBOSS_STEPS_SOCKET_Y, timing->y_accel,
                                         timing->y_speed));
}

static int cycle_home(void *user)
{
    emboss_cycle *cycle = user;

    memset(cycle->pending, 0, sizeof cycle->pending);
    if (!cycle->board.home(cycle->board.user) || stopped(cycle)) {
        return 0;
    }
    emboss_steps_homed(&cycle->steps);
    cycle->rest_us = now(cycle);
    /* The sensors have to agree before the first press. */
    return pins_clear(cycle) && wheels_agree(cycle) &&
           cycle->board.home_trip(cycle->board.user, &cycle->home_ref_um);
}

static void cycle_set_enable(void *user, int enabled)
{
    emboss_cycle *cycle = user;

    if (!enabled) {
        memset(cycle->pending, 0, sizeof cycle->pending);
    }
    if (cycle->board.set_enable != NULL) {
        cycle->board.set_enable(cycle->board.user, enabled);
    }
}

void emboss_cycle_init(emboss_cycle *cycle, emboss_pipeline *pipeline, const emboss_board *board,
                       const emboss_cycle_timing *timing, const emboss_axis_drive *x_drive,
                       const emboss_axis_drive *y_drive)
{
    memset(cycle, 0, sizeof *cycle);
    cycle->pipeline = pipeline;
    cycle->board = *board;
    cycle->timing = *timing;
    emboss_steps_init(&cycle->steps, x_drive, y_drive, hold_steps, cycle);
    emboss_steps_as_motor(&cycle->steps, &cycle->step_list);
}

void emboss_cycle_as_motor(emboss_cycle *cycle, emboss_motor *out)
{
    memset(out, 0, sizeof *out);
    out->user = cycle;
    out->press = cycle_press;
    out->travel_x = cycle_travel_x;
    out->feed_y = cycle_feed_y;
    out->set_enable = cycle_set_enable;
    out->home = cycle_home;
}
