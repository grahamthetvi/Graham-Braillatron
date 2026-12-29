#include "emboss_motion.h"

#include <math.h>
#include <string.h>

#define TICKS_PER_S (EMBOSS_TICKS_PER_US * 1000000.0f)
#define TURN EMBOSS_STEPS_PRESS_TURN
#define X_TURN_STEPS ((int32_t)(EMBOSS_STEPS_FULL_STEPS_PER_REV * EMBOSS_STEPS_MICROSTEPS))
#define SAMPLES 3 /* an input must read the same on this many steps in a row */
/* How far to turn back into a notch. A magnetic sensor catches later than it lets go. */
#if EMBOSSER_VERSION == 2
#define LOOK_BACK (TURN / 16)
#else
#define LOOK_BACK (TURN / 8)
#endif
#define LOOK_AGAIN (20u * EMBOSS_TICKS_PER_US)

/*
 * On version 3 every width and angle here is UNMEASURED. They come from the 3D
 * model and the version 3 plan's sensor estimates, not from a real magnet.
 */
const emboss_homing emboss_homing_design = {
    .start_wait_us = 1200000,
    .turn_speed = 1600, /* half a turn a second */
    .turn_accel = 80000,
    .x_speed = 3200, /* 40 mm/s */
    .x_slow = 800,
    .x_accel = 160000,
    .x_travel_um = EMBOSSER_CARRIAGE_TRAVEL_UM + 10000, /* from anywhere on the rail */
    .x_back_um = 3000,
    .x_past_um = 1000,
#if EMBOSSER_VERSION == 2
    .press_notch = 1173,      /* 132 degrees */
    .press_notch_slack = 120, /* 13 degrees */
    .wheel_notch_min = 24,    /* the disc's notch is 84 steps at the beam */
    .wheel_notch_max = 160,
    .press_clear_half = 631,  /* 71 degrees, from the 3D model */
    .press_slip = 48          /* a slipped stepper jumps at least 64 */
#else
    /*
     * "Die is up" should go away 45 to 76 degrees after the top. By 76 the die
     * is already on the paper, so homing refuses a sensor that is any later.
     */
    .press_notch = 1075,
    .press_notch_slack = 275,
    .wheel_notch_min = 60,    /* 142 to 213 is expected */
    .wheel_notch_max = 320,
    .press_clear_half = 675,  /* the die meets the paper. Homing measures a closer one */
    .press_slip = 48,         /* a slipped stepper jumps at least 64 */
    /*
     * The magnet sits 202.5 degrees round from blank on both wheels, and the
     * sensor is on wheel A's right and wheel B's left. Forward is from blank to
     * dot 1. If a motor's direction is wrong, every letter is wrong.
     */
    .wheel_magnet = {1000, -600},
    .wheel_slip = 32
#endif
};

/* ------------------------------------------------------------------ plans */

static void add_ramp(emboss_plan *plan, float v, float a, float t, float x)
{
    emboss_ramp *ramp = &plan->ramp[plan->ramps];

    if (x <= 0.0f) {
        return;
    }
    ramp->at_t = plan->t;
    ramp->at_x = plan->x;
    ramp->v = v;
    ramp->a = a;
    ramp->t = t;
    ramp->x = x;
    plan->ramps++;
    plan->t += t;
    plan->x += x;
}

void emboss_plan_move(emboss_plan *plan, int32_t steps, uint32_t accel, uint32_t speed)
{
    float n = (float)steps;
    float a = (float)accel / (TICKS_PER_S * TICKS_PER_S);
    float v = (float)speed / TICKS_PER_S;
    float up = v * v / (2.0f * a);

    memset(plan, 0, sizeof *plan);
    if (2.0f * up > n) {
        up = n / 2.0f;
        v = sqrtf(n * a);
    }
    add_ramp(plan, 0.0f, a, v / a, up);
    add_ramp(plan, v, 0.0f, (n - 2.0f * up) / v, n - 2.0f * up);
    add_ramp(plan, v, -a, v / a, up);
    plan->x = n;
}

float emboss_plan_time(const emboss_plan *plan, int *ramp, float x)
{
    const emboss_ramp *r = &plan->ramp[*ramp];
    float d;
    float square;

    while (*ramp + 1 < plan->ramps && x > r->at_x + r->x) {
        (*ramp)++;
        r = &plan->ramp[*ramp];
    }
    d = x - r->at_x;
    if (d <= 0.0f) {
        return r->at_t;
    }
    square = r->v * r->v + 2.0f * r->a * d;
    if (square < 0.0f) {
        square = 0.0f;
    }
    return r->at_t + 2.0f * d / (r->v + sqrtf(square));
}

static void plan_state(const emboss_plan *plan, float t, float *x, float *v)
{
    int i;

    *x = plan->x;
    *v = 0.0f;
    for (i = plan->ramps - 1; i >= 0; i--) {
        const emboss_ramp *r = &plan->ramp[i];

        if (t >= r->at_t) {
            float into = t - r->at_t;

            if (into > r->t) {
                into = r->t;
            }
            *x = r->at_x + r->v * into + 0.5f * r->a * into * into;
            *v = r->v + r->a * into;
            return;
        }
    }
    *x = 0.0f;
}

/* ---------------------------------------------------------------- running */

static void set_next_alarm(emboss_motion *motion, uint8_t socket)
{
    emboss_axis_state *axis = &motion->axis[socket];
    float t = axis->plan.t;

    if (axis->made < axis->steps) {
        t = emboss_plan_time(&axis->plan, &axis->ramp, axis->first_x + (float)axis->made);
    }
    motion->hal.set_alarm(motion->hal.user, socket, axis->start_tick + (uint32_t)t);
}

/* The plan is filled in and alarms are held off, or this axis is not active. */
static void run_plan(emboss_motion *motion, uint8_t socket, int32_t steps, float first_x)
{
    emboss_axis_state *axis = &motion->axis[socket];

    axis->steps = steps;
    axis->made = 0;
    axis->ramp = 0;
    axis->first_x = first_x;
    axis->start_tick = motion->hal.ticks(motion->hal.user);
    axis->not_clear_run = 0;
    axis->active = 1;
    set_next_alarm(motion, socket);
}

void emboss_motion_halt(emboss_motion *motion)
{
    uint8_t socket;

    motion->hal.lock(motion->hal.user);
    for (socket = 0; socket < EMBOSS_SOCKETS; socket++) {
        if (motion->axis[socket].active) {
            motion->hal.clear_alarm(motion->hal.user, socket);
        }
        motion->axis[socket].active = 0;
        motion->axis[socket].watching = 0;
    }
    motion->press_turning = 0;
    motion->hal.unlock(motion->hal.user);
}

int emboss_motion_moving(const emboss_motion *motion)
{
    uint8_t socket;

    for (socket = 0; socket < EMBOSS_SOCKETS; socket++) {
        if (motion->axis[socket].active) {
            return 1;
        }
    }
    return 0;
}

static int input(const emboss_motion *motion, emboss_input which)
{
    return motion->hal.input(motion->hal.user, which) != 0;
}

/*
 * Zero if this step must not be made. On version 3 no step is ever made on a
 * reading that is not clear, because the die would be holding the wheel's pins.
 * The move waits a moment and looks again, so one bad reading costs no page. On
 * version 2 up to two steps are made before everything stops.
 */
static int way_is_clear(emboss_motion *motion, emboss_axis_state *axis)
{
    if (motion->bench || input(motion, EMBOSS_INPUT_PINS_CLEAR)) {
        axis->not_clear_run = 0;
        return 1;
    }
    axis->not_clear_run++;
    if (axis->not_clear_run < SAMPLES) {
#if EMBOSSER_VERSION == 2
        return 1;
#else
        axis->start_tick += LOOK_AGAIN; /* the rest of the move is that much later */
        set_next_alarm(motion, (uint8_t)(axis - motion->axis));
        return 0;
#endif
    }
    motion->guard = 1;
    emboss_motion_halt(motion);
    return 0;
}

static void brake(emboss_axis_state *axis, uint32_t now)
{
    emboss_plan plan;
    float x;
    float v;
    float next = axis->first_x + (float)axis->made;
    int32_t steps;

    plan_state(&axis->plan, (float)(now - axis->start_tick), &x, &v);
    memset(&plan, 0, sizeof plan);
    steps = (int32_t)(v * v / (2.0f * axis->stop_a)) + 1;
    if (steps > axis->steps - axis->made) {
        return; /* already stopping sooner than that */
    }
    /* One smooth ramp that ends exactly half a step after the last pulse. */
    add_ramp(&plan, v, -v * v / (2.0f * (float)steps), 2.0f * (float)steps / v, (float)steps);
    axis->plan = plan;
    axis->start_tick = now;
    axis->first_x = next - x > 0.0f && next - x < 1.0f ? next - x : 0.5f;
    axis->steps = steps;
    axis->made = 0;
    axis->ramp = 0;
}

static void watch(emboss_motion *motion, emboss_axis_state *axis)
{
    if (!axis->watching) {
        return;
    }
#if EMBOSSER_VERSION >= 3
    if (axis->watch_after) {
        axis->watch_run = input(motion, axis->watch_input) != axis->watch_level
                              ? axis->watch_run + 1
                              : 0;
        if (axis->watch_run == SAMPLES) {
            axis->watch_after = 0;
            axis->watch_run = 0;
        }
        return;
    }
#endif
    if (input(motion, axis->watch_input) != axis->watch_level) {
        axis->watch_run = 0;
        return;
    }
    if (axis->watch_run == 0) {
        axis->watch_at = axis->at;
    }
    axis->watch_run++;
    if (axis->watch_run < SAMPLES) {
        return;
    }
    axis->watching = 0;
    axis->watch_seen = 1;
    if (axis->watch_stops) {
        brake(axis, motion->hal.ticks(motion->hal.user));
    }
}

void emboss_motion_alarm(emboss_motion *motion, uint8_t socket)
{
    emboss_axis_state *axis = &motion->axis[socket];

    if (!axis->active) {
        return;
    }
    if (axis->made >= axis->steps) {
        axis->active = 0;
        axis->watching = 0;
        if (socket == EMBOSS_STEPS_SOCKET_PRESS) {
            motion->press_turning = 0;
        }
        return;
    }
    if (socket != EMBOSS_STEPS_SOCKET_PRESS && !way_is_clear(motion, axis)) {
        return;
    }
    /* The pulse is as long as the sums that follow, about a microsecond. */
    motion->hal.step(motion->hal.user, socket, 1);
    axis->made++;
    axis->at += axis->sign;
    watch(motion, axis);
    set_next_alarm(motion, socket);
    motion->hal.step(motion->hal.user, socket, 0);
}

/* --------------------------------------------------------- the board calls */

static uint64_t board_now(void *user)
{
    const emboss_motion *motion = user;

    return motion->hal.now_us(motion->hal.user);
}

static void board_wait(void *user)
{
    emboss_motion *motion = user;

    motion->wait(motion->user);
}

static void start_watch(emboss_axis_state *axis, emboss_input which, int level, float stop_a)
{
    axis->watch_input = which;
    axis->watch_level = level;
    axis->watch_stops = stop_a > 0.0f;
    axis->stop_a = stop_a;
    axis->watch_run = 0;
    axis->watch_seen = 0;
#if EMBOSSER_VERSION >= 3
    axis->watch_after = 0;
#endif
    axis->watching = 1;
}

static void board_move(void *user, uint8_t socket, int32_t steps, uint32_t accel, uint32_t speed)
{
    emboss_motion *motion = user;
    emboss_axis_state *axis;

    if (socket >= EMBOSS_SOCKETS || !motion->enabled || steps == 0 || accel == 0 || speed == 0 ||
        motion->axis[socket].active) {
        return;
    }
    axis = &motion->axis[socket];
    axis->sign = steps > 0 ? 1 : -1;
    steps *= axis->sign;
    motion->hal.direction(motion->hal.user, socket, axis->sign > 0);
    if (socket == EMBOSS_STEPS_SOCKET_X && axis->sign < 0 && !axis->watching) {
        start_watch(axis, EMBOSS_INPUT_HOME_SWITCH, 1, 0.0f);
    }
    emboss_plan_move(&axis->plan, steps, accel, speed);
    motion->hal.lock(motion->hal.user);
    run_plan(motion, socket, steps, 0.5f);
    motion->hal.unlock(motion->hal.user);
}

static int board_busy(void *user, uint8_t socket)
{
    const emboss_motion *motion = user;

    return socket < EMBOSS_SOCKETS && motion->axis[socket].active;
}

/*
 * One turn: slow through the clear part, fast through the paper, then braking so
 * that it stops exactly at the bottom. If this is called while it is braking, it
 * slows only as much as it needs to.
 */
static void board_press(void *user, uint32_t clear_us, uint32_t stroke_us)
{
    emboss_motion *motion = user;
    emboss_axis_state *axis = &motion->axis[EMBOSS_STEPS_SOCKET_PRESS];
#if EMBOSSER_VERSION == 2
    float half = (float)motion->homing.press_clear_half;
#else
    /* The sensor's own edge. It is never later than the die reaching the paper. */
    float half = (float)motion->press_edge;
#endif
    float stroke = (float)TURN - 2.0f * half;
    float wait = (float)clear_us * EMBOSS_TICKS_PER_US;
    emboss_plan plan;
    float x = 0.0f; /* from the bottom; before it is negative */
    float v = 0.0f;
    float top;
    float a;
    float low;
    float first;
    int32_t left = 0; /* steps still to go to the bottom */

    if (!motion->enabled || stroke_us == 0) {
        return;
    }
#if EMBOSSER_VERSION >= 3
    if (motion->press_edge == 0) {
        return; /* not homed */
    }
#endif
    if (axis->watch_seen) {
        int32_t off = axis->watch_at - motion->press_edge;

        if (off > motion->homing.press_slip || off < -motion->homing.press_slip) {
            motion->guard = 1; /* the press slipped a step */
            emboss_motion_halt(motion);
            return;
        }
    }
    motion->hal.lock(motion->hal.user);
    if (axis->active) {
        uint32_t now = motion->hal.ticks(motion->hal.user);

        plan_state(&axis->plan, (float)(now - axis->start_tick), &x, &v);
        x -= axis->plan.x;
        left = axis->steps - axis->made;
        if (!motion->press_turning || x < -half) {
            motion->guard = 1; /* asked for a press in the middle of one */
            motion->hal.unlock(motion->hal.user);
            emboss_motion_halt(motion);
            return;
        }
    }
    top = stroke / ((float)stroke_us * EMBOSS_TICKS_PER_US);
    a = top * top / (2.0f * half);
    memset(&plan, 0, sizeof plan);
    /* Brake to low, hold it, and speed up again, all in the time given. */
    low = v + top - a * wait;
    if (low > v) {
        low = v;
    }
    if (low > 0.0f) {
        float hold = -x + half - (v * v + top * top - 2.0f * low * low) / (2.0f * a);

        add_ramp(&plan, v, -a, (v - low) / a, (v * v - low * low) / (2.0f * a));
        add_ramp(&plan, low, 0.0f, hold / low, hold);
        add_ramp(&plan, low, a, (top - low) / a, (top * top - low * low) / (2.0f * a));
    } else {
        add_ramp(&plan, v, -a, v / a, -x);
        if (plan.t < wait - top / a) {
            plan.t = wait - top / a; /* stand still at the bottom */
        }
        plan.x = -x;
        add_ramp(&plan, 0.0f, a, top / a, half);
    }
    add_ramp(&plan, top, 0.0f, (float)stroke_us * EMBOSS_TICKS_PER_US, stroke);
    add_ramp(&plan, top, -a, top / a, half);
    plan.x = -x + (float)TURN;

    first = 0.5f - (float)left - x;
    if (first < 0.0f) {
        first = 0.0f;
    }
    axis->plan = plan;
    axis->sign = 1;
    axis->at = -left; /* counts from the bottom of this turn */
    motion->press_turning = 1;
    motion->hal.direction(motion->hal.user, EMBOSS_STEPS_SOCKET_PRESS, 1);
    start_watch(axis, EMBOSS_INPUT_PINS_CLEAR, 0, 0.0f);
    run_plan(motion, EMBOSS_STEPS_SOCKET_PRESS, left + TURN, first);
    motion->hal.unlock(motion->hal.user);
}

static int board_pins_clear(void *user)
{
    return input(user, EMBOSS_INPUT_PINS_CLEAR);
}

static int board_wheel_blank(void *user, uint8_t socket)
{
    return input(user, socket == EMBOSS_STEPS_SOCKET_WHEEL_A ? EMBOSS_INPUT_WHEEL_A
                                                             : EMBOSS_INPUT_WHEEL_B);
}

static int board_home_trip(void *user, int32_t *x_um)
{
    const emboss_motion *motion = user;
    const emboss_axis_state *axis = &motion->axis[EMBOSS_STEPS_SOCKET_X];

    *x_um = (int32_t)((int64_t)axis->watch_at * EMBOSS_STEPS_X_ROTATION_UM / X_TURN_STEPS);
    return axis->watch_seen;
}

static void board_enable(void *user, int enabled)
{
    emboss_motion *motion = user;

    enabled = enabled && motion->allowed;
    if (!enabled) {
        emboss_motion_halt(motion);
    } else if (!motion->enabled) {
        motion->guard = 0;
    }
    if (motion->enabled != enabled) {
        motion->hal.enable(motion->hal.user, enabled);
    }
    motion->enabled = enabled;
}

/* ----------------------------------------------------------------- homing */

static int still(emboss_motion *motion, uint8_t socket)
{
    while (motion->axis[socket].active) {
        motion->wait(motion->user);
    }
    return motion->enabled && !motion->guard;
}

int emboss_motion_move_and_wait(emboss_motion *motion, uint8_t socket, int32_t steps,
                                uint32_t accel, uint32_t speed)
{
    motion->axis[socket].watching = 0;
    board_move(motion, socket, steps, accel, speed);
    return still(motion, socket);
}

/* Move until the input reads level, then brake. Zero if it never did. */
static int move_until(emboss_motion *motion, uint8_t socket, int32_t steps, uint32_t accel,
                      uint32_t speed, emboss_input which, int level)
{
    emboss_axis_state *axis = &motion->axis[socket];

    start_watch(axis, which, level, (float)accel / (TICKS_PER_S * TICKS_PER_S));
    board_move(motion, socket, steps, accel, speed);
    return still(motion, socket) && axis->watch_seen;
}

/*
 * Find the middle of a notch. Both edges are found from inside it, so the
 * sensor's own lag and beam width cancel out.
 */
int emboss_motion_home_turning(emboss_motion *motion, uint8_t socket)
{
    const emboss_homing *homing = &motion->homing;
    emboss_axis_state *axis = &motion->axis[socket];
    int is_press = socket == EMBOSS_STEPS_SOCKET_PRESS;
    emboss_input which = is_press                                ? EMBOSS_INPUT_PINS_CLEAR
                         : socket == EMBOSS_STEPS_SOCKET_WHEEL_A ? EMBOSS_INPUT_WHEEL_A
                                                                 : EMBOSS_INPUT_WHEEL_B;
    int32_t widest = is_press ? homing->press_notch + homing->press_notch_slack
                              : homing->wheel_notch_max;
    int32_t narrowest = is_press ? homing->press_notch - homing->press_notch_slack
                                 : homing->wheel_notch_min;
    uint32_t accel = homing->turn_accel;
    uint32_t speed = homing->turn_speed;
    int32_t ahead;
    int32_t width;

    if (!input(motion, which) &&
        !move_until(motion, socket, TURN + TURN / 8, accel, speed, which, 1)) {
        return 0; /* never saw light: unplugged, or the shaft is stuck */
    }
    if (!move_until(motion, socket, widest + TURN / 32, accel, speed, which, 0)) {
        return 0; /* never saw dark */
    }
    ahead = axis->watch_at;
    if (!move_until(motion, socket, -LOOK_BACK, accel, speed, which, 1) ||
        !move_until(motion, socket, -(widest + TURN / 32), accel, speed, which, 0)) {
        return 0;
    }
    width = ahead - axis->watch_at;
    if (width < narrowest || width > widest) {
        return 0; /* not this disc's notch */
    }
#if EMBOSSER_VERSION == 2
    if (!emboss_motion_move_and_wait(motion, socket, axis->watch_at + width / 2 - axis->at, accel,
                                     speed)) {
        return 0;
    }
#else
    {
        int wheel = socket == EMBOSS_STEPS_SOCKET_WHEEL_B;
        int32_t blank = is_press ? 0 : -homing->wheel_magnet[wheel];

        if (!emboss_motion_move_and_wait(motion, socket,
                                         axis->watch_at + width / 2 + blank - axis->at, accel,
                                         speed)) {
            return 0;
        }
        if (!is_press) {
            motion->wheel_half[wheel] = width / 2;
            axis->at = 0;
            axis->watch_seen = 0;
            return !input(motion, which); /* on blank its magnet is far from the sensor */
        }
    }
#endif
    axis->at = 0;
    axis->watch_seen = 0;
    if (is_press) {
        motion->press_edge = width / 2;
    }
    return input(motion, which);
}

#if EMBOSSER_VERSION >= 3
/*
 * The other wheel's magnet may be resting in front of the sensor, and then this
 * wheel's can't be told apart. A quarter turn takes it well away.
 */
static int home_wheel(emboss_motion *motion, uint8_t socket, uint8_t other)
{
    if (emboss_motion_home_turning(motion, socket)) {
        return 1;
    }
    return motion->enabled && !motion->guard &&
           emboss_motion_move_and_wait(motion, other, TURN / 4, motion->homing.turn_accel,
                                       motion->homing.turn_speed) &&
           emboss_motion_home_turning(motion, socket);
}

/* Turn until the magnet has come and gone. Zero if it left at the wrong step. */
static int magnet_leaves_at(emboss_motion *motion, uint8_t socket, int32_t steps, int32_t want,
                            uint32_t accel, uint32_t speed)
{
    emboss_axis_state *axis = &motion->axis[socket];
    int32_t off;

    start_watch(axis, EMBOSS_INPUT_WHEEL_A, 0, 0.0f);
    axis->watch_after = 1;
    board_move(motion, socket, steps, accel, speed);
    if (!still(motion, socket) || !axis->watch_seen) {
        return 0;
    }
    off = axis->watch_at - want;
    return off <= motion->homing.wheel_slip && off >= -motion->homing.wheel_slip;
}

/* From blank, past the magnet and back again, so each of its edges is met from inside. */
static int board_check_wheel(void *user, uint8_t socket, uint32_t accel, uint32_t speed)
{
    emboss_motion *motion = user;
    int wheel = socket == EMBOSS_STEPS_SOCKET_WHEEL_B;
    int32_t blank = motion->axis[socket].at;
    int32_t magnet = motion->homing.wheel_magnet[wheel];
    int32_t way = magnet > 0 ? 1 : -1;
    int32_t half = motion->wheel_half[wheel] * way;
    int32_t past = magnet + half + way * 2 * motion->homing.wheel_slip;

    return !input(motion, EMBOSS_INPUT_WHEEL_A) &&
           magnet_leaves_at(motion, socket, past, blank + magnet + half, accel, speed) &&
           magnet_leaves_at(motion, socket, -past, blank + magnet - half, accel, speed);
}
#endif

static int32_t x_steps(int32_t um)
{
    return (int32_t)((int64_t)um * X_TURN_STEPS / EMBOSS_STEPS_X_ROTATION_UM);
}

int emboss_motion_home_carriage(emboss_motion *motion)
{
    const emboss_homing *homing = &motion->homing;
    const uint8_t socket = EMBOSS_STEPS_SOCKET_X;
    emboss_axis_state *axis = &motion->axis[socket];
    int32_t trip;

    if (!input(motion, EMBOSS_INPUT_HOME_SWITCH) &&
        !move_until(motion, socket, -x_steps(homing->x_travel_um), homing->x_accel,
                    homing->x_speed, EMBOSS_INPUT_HOME_SWITCH, 1)) {
        return 0;
    }
    /* Off the switch, and a little further. It must let go, or it is broken. */
    if (!move_until(motion, socket, 3 * x_steps(homing->x_back_um), homing->x_accel,
                    homing->x_speed, EMBOSS_INPUT_HOME_SWITCH, 0) ||
        !emboss_motion_move_and_wait(motion, socket, x_steps(homing->x_back_um), homing->x_accel,
                                     homing->x_speed) ||
        input(motion, EMBOSS_INPUT_HOME_SWITCH)) {
        return 0;
    }
    if (!move_until(motion, socket, -3 * x_steps(homing->x_back_um), homing->x_accel,
                    homing->x_slow, EMBOSS_INPUT_HOME_SWITCH, 1)) {
        return 0;
    }
    trip = axis->watch_at;
    if (!emboss_motion_move_and_wait(motion, socket, trip - x_steps(homing->x_past_um) - axis->at,
                                     homing->x_accel, homing->x_slow)) {
        return 0;
    }
    axis->at = 0;
    axis->watch_at = x_steps(homing->x_past_um);
    axis->watch_seen = 1;
    return input(motion, EMBOSS_INPUT_HOME_SWITCH);
}

/*
 * The press goes first, because the pins may still be through the paper. The
 * short wait gives hands time to move away.
 */
static int board_home(void *user)
{
    emboss_motion *motion = user;
    uint64_t start = board_now(motion);

    if (emboss_motion_moving(motion) || !motion->ready(motion->user)) {
        return 0;
    }
    while (motion->enabled && board_now(motion) - start < motion->homing.start_wait_us) {
        motion->wait(motion->user);
    }
    return motion->enabled && emboss_motion_home_turning(motion, EMBOSS_STEPS_SOCKET_PRESS) &&
#if EMBOSSER_VERSION == 2
           emboss_motion_home_turning(motion, EMBOSS_STEPS_SOCKET_WHEEL_A) &&
           emboss_motion_home_turning(motion, EMBOSS_STEPS_SOCKET_WHEEL_B) &&
#else
           home_wheel(motion, EMBOSS_STEPS_SOCKET_WHEEL_A, EMBOSS_STEPS_SOCKET_WHEEL_B) &&
           home_wheel(motion, EMBOSS_STEPS_SOCKET_WHEEL_B, EMBOSS_STEPS_SOCKET_WHEEL_A) &&
#endif
           emboss_motion_home_carriage(motion);
}

void emboss_motion_init(emboss_motion *motion, const emboss_hal *hal, const emboss_homing *homing,
                        void (*wait)(void *user), int (*ready)(void *user), void *user)
{
    memset(motion, 0, sizeof *motion);
    motion->hal = *hal;
    motion->homing = *homing;
    motion->wait = wait;
    motion->ready = ready;
    motion->user = user;
    motion->hal.enable(motion->hal.user, 0);
}

void emboss_motion_as_board(emboss_motion *motion, emboss_board *out)
{
    memset(out, 0, sizeof *out);
    out->user = motion;
    out->now_us = board_now;
    out->wait = board_wait;
    out->move = board_move;
    out->busy = board_busy;
    out->press = board_press;
    out->pins_clear = board_pins_clear;
    out->wheel_blank = board_wheel_blank;
#if EMBOSSER_VERSION >= 3
    out->check_wheel = board_check_wheel;
#endif
    out->home_trip = board_home_trip;
    out->home = board_home;
    out->set_enable = board_enable;
}
