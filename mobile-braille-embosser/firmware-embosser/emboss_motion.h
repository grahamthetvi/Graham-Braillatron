/*
 * Turns "move this socket" into step pulses, and finds zero. This is the
 * emboss_board that emboss_cycle asks for. It has no STM32 code in it: pins and
 * timers come in through emboss_hal, so the tests run it on a pretend machine.
 *
 * Every step time is worked out from the start of the move, so rounding never
 * adds up. One alarm per motor calls emboss_motion_alarm, which makes one step
 * and sets the next alarm.
 *
 * Paper, carriage, and wheels may move only while the press sensor says the
 * pins are clear. That is checked on every one of their steps. If it is ever
 * untrue, all motors stop where they are. On version 3 the step is not made either,
 * so a wheel never turns while the sensor says the die is down. The bench commands
 * skip this check, so they are for loose motors only.
 */

#ifndef EMBOSS_MOTION_H
#define EMBOSS_MOTION_H

#include "emboss_cycle.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EMBOSS_TICKS_PER_US 10u /* the step clock runs at 10 MHz */
#define EMBOSS_SOCKETS 8u       /* 3 to 7 are used */

/* Inputs. Each is wired so that a pulled-out plug gives the safe answer. */
typedef enum emboss_input {
#if EMBOSSER_VERSION == 2
    EMBOSS_INPUT_WHEEL_A = 0, /* 1 in the notch. Unplugged: 0 */
    EMBOSS_INPUT_WHEEL_B,     /* 1 in the notch. Unplugged: 0 */
    EMBOSS_INPUT_PINS_CLEAR,  /* 1 in the wide notch. Unplugged: 0 */
#else
    /* One sensor between the wheels sees either one's magnet. Unplugged: 0 */
    EMBOSS_INPUT_WHEEL_A = 0,
    EMBOSS_INPUT_WHEEL_B = 0,
    EMBOSS_INPUT_PINS_CLEAR, /* 1 while the die is up. Unplugged: 0 */
#endif
    EMBOSS_INPUT_HOME_SWITCH, /* 1 while the carriage presses it. Unplugged: 1 */
    EMBOSS_INPUT_PAPER,       /* 1 with paper. Unplugged: 0 */
    EMBOSS_INPUTS
} emboss_input;

typedef struct emboss_hal {
    void *user;
    uint32_t (*ticks)(void *user);  /* 10 MHz, wraps */
    uint64_t (*now_us)(void *user); /* never wraps */
    /* Call emboss_motion_alarm at this tick, or at once if it has passed. */
    void (*set_alarm)(void *user, uint8_t socket, uint32_t tick);
    void (*clear_alarm)(void *user, uint8_t socket);
    void (*step)(void *user, uint8_t socket, int level);
    void (*direction)(void *user, uint8_t socket, int forward);
    void (*enable)(void *user, int on); /* all five drivers */
    int (*input)(void *user, emboss_input which);
    uint32_t (*supply_mv)(void *user); /* PWR IN */
    size_t (*link_read)(void *user, uint8_t *data, size_t len);
    void (*link_write)(void *user, const uint8_t *data, size_t len);
    /* One driver's serial wire. Sends, then reads want bytes. Zero if they
     * did not come. Called only while nothing moves. */
    int (*driver)(void *user, uint8_t socket, const uint8_t *data, size_t len, uint8_t *reply,
                  size_t want);
    void (*lock)(void *user); /* hold off alarms */
    void (*unlock)(void *user);
    void (*idle)(void *user); /* feeds the watchdog; well under 1 ms */
} emboss_hal;

/* A stretch of steady acceleration. A pause is a gap before the next at_t. */
typedef struct emboss_ramp {
    float at_t; /* ticks since the start of the plan */
    float at_x; /* steps since the start of the plan */
    float v;    /* steps per tick at its start */
    float a;    /* steps per tick per tick */
    float t;
    float x;
} emboss_ramp;

#define EMBOSS_RAMPS 5

typedef struct emboss_plan {
    emboss_ramp ramp[EMBOSS_RAMPS];
    int ramps;
    float t; /* the whole plan */
    float x;
} emboss_plan;

typedef struct emboss_axis_state {
    emboss_plan plan;
    uint32_t start_tick;
    float first_x;       /* where the next step falls in the plan */
    int32_t steps;       /* in this plan */
    int32_t made;
    int ramp;
    int sign;
    int32_t at;          /* steps sent since zero */
    volatile int active;
    int not_clear_run;
    /* Watch an input for a change while moving. */
    int watching;
    emboss_input watch_input;
    int watch_level;
    int watch_stops;     /* slow to a stop once it is seen */
    int watch_run;
#if EMBOSSER_VERSION >= 3
    int watch_after; /* first wait for the other level to be seen */
#endif
    int32_t watch_at;    /* where it changed */
    volatile int watch_seen;
    float stop_a;        /* braking for watch_stops */
} emboss_axis_state;

typedef struct emboss_homing {
    uint32_t start_wait_us;  /* from the go-ahead to the first move */
    uint32_t turn_speed;     /* press and wheels, steps/s */
    uint32_t turn_accel;
    uint32_t x_speed;        /* first run at the switch */
    uint32_t x_slow;         /* second, slower run */
    uint32_t x_accel;
    int32_t x_travel_um;     /* give up after this far */
    int32_t x_back_um;       /* back off this far between the two runs */
    int32_t x_past_um;       /* X = 0 is this far past where the switch changes */
    int32_t press_notch;     /* widths in steps */
    int32_t press_notch_slack;
    int32_t wheel_notch_min;
    int32_t wheel_notch_max;
    int32_t press_clear_half; /* the pins are clear this far each side of zero */
    int32_t press_slip;       /* more than this off at the notch edge is a slip */
#if EMBOSSER_VERSION >= 3
    int32_t wheel_magnet[2];  /* steps from blank to where wheel A's and B's magnet is seen */
    int32_t wheel_slip;       /* a magnet further than this from its place is a slip */
#endif
} emboss_homing;

extern const emboss_homing emboss_homing_design;

typedef struct emboss_motion {
    emboss_hal hal;
    emboss_homing homing;
    void *user;
    void (*wait)(void *user);
    int (*ready)(void *user);
    emboss_axis_state axis[EMBOSS_SOCKETS];
    int allowed; /* set once the drivers are ready; until then nothing switches on */
    int enabled;
    int bench; /* loose motors: no pins-clear check on moves */
    volatile int guard;        /* something moved while the pins were not clear */
#if EMBOSSER_VERSION >= 3
    int32_t wheel_half[2];     /* half the width of each wheel's pulse, in steps */
#endif
    int press_edge;            /* where the notch ended while homing, in steps */
    int press_turning;
} emboss_motion;

/*
 * wait is called over and over while something moves. It may cut the motors.
 * ready is asked before homing, and may refuse it.
 */
void emboss_motion_init(emboss_motion *motion, const emboss_hal *hal, const emboss_homing *homing,
                        void (*wait)(void *user), int (*ready)(void *user), void *user);
void emboss_motion_as_board(emboss_motion *motion, emboss_board *out);

/* From the timer interrupt. */
void emboss_motion_alarm(emboss_motion *motion, uint8_t socket);

/* Stop every pulse now. Positions are lost. */
void emboss_motion_halt(emboss_motion *motion);
int emboss_motion_moving(const emboss_motion *motion);

/* Used by the bench commands. Zero if it was stopped or did not find zero. */
int emboss_motion_move_and_wait(emboss_motion *motion, uint8_t socket, int32_t steps,
                                uint32_t accel, uint32_t speed);
int emboss_motion_home_turning(emboss_motion *motion, uint8_t socket);
int emboss_motion_home_carriage(emboss_motion *motion);

/* For the tests: when step n (from 1) of a plan falls, in ticks. */
void emboss_plan_move(emboss_plan *plan, int32_t steps, uint32_t accel, uint32_t speed);
float emboss_plan_time(const emboss_plan *plan, int *ramp, float x);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_MOTION_H */
