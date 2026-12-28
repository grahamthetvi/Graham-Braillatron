#ifndef EMBOSS_SIM_H
#define EMBOSS_SIM_H

#include "emboss_machine.h"
#include "emboss_radio.h"

/*
 * A pretend embosser that knows nothing but wires. It is given step pulses and
 * driver settings, turns them into shaft angles, and gives back what the
 * sensors would see. The real ESP32-S3 code sends it a file.
 *
 * What the machine truly does is checked, not what its sensors say:
 *   - nothing moves while the pins are in the paper
 *   - no motor is stepped faster than it was told to go
 *   - the dots on the sheet read back as the text that was sent
 */

#define TICK EMBOSS_TICKS_PER_US
#define IDLE_TICKS (40u * TICK)
#define BYTE_TICKS (868u) /* 115200 baud */
#define PAGES 4
#if EMBOSSER_VERSION == 2
#define CLEAR_HALF 631  /* pins truly out of the paper */
#define NOTCH_HALF 586
#else
/* The die meets the paper at 76 degrees. Its sensor lets go at 60 and sees it again at 52. */
#define CLEAR_HALF 675
#define PRESS_OFF 533
#define PRESS_ON 462
/* Each wheel's magnet: where it is, from blank, and the same for the shared sensor. */
#define MAGNET_A 1000
#define MAGNET_B (-600)
#define MAGNET_OFF 107
#define MAGNET_ON 71
#endif
#define WHEEL_NOTCH 42
#define SWITCH_AT 80    /* the carriage switch, in steps from X = 0 */
#define PIPE 8192u
/* Between one page of paper and two, in feed steps. */
#define SECOND_PAGE (EMBOSSER_VERSION == 2 ? 40000 : 10000)

typedef struct pretend_driver {
    uint32_t reg[128];
    uint8_t count;
    int dead;
    int drop;     /* lose this many writes */
    int lose_reg; /* lose one write to this register */
} pretend_driver;

typedef struct sim {
    uint64_t now;
    emboss_machine machine;
    emboss_radio radio;
    embosser_link_parser back;
    int alarm_on[EMBOSS_SOCKETS];
    uint64_t alarm_at[EMBOSS_SOCKETS];
    int forward[EMBOSS_SOCKETS];
    int level[EMBOSS_SOCKETS];
    int64_t at[EMBOSS_SOCKETS]; /* true position */
    int64_t steps[EMBOSS_SOCKETS];
    uint64_t last_step[EMBOSS_SOCKETS];
    uint64_t least_gap[EMBOSS_SOCKETS];
    int enabled;
    int times_enabled;
    uint32_t mv;
    pretend_driver driver[EMBOSS_SOCKETS];
    int locked;
    /* the wire from the ESP32-S3 */
    uint8_t pipe[PIPE];
    size_t pipe_in;
    size_t pipe_out;
    uint64_t pipe_at;
    int link_cut;
    int beating;
    uint64_t beat_at;
    braillatron_job_state state;
    braillatron_fault_reason fault;
    int done;
    /* the sheet */
    uint8_t cells[PAGES][EMBOSSER_PAGE_LINES][EMBOSSER_LINE_CELLS];
    int bad_dots;
    int moved_in_paper;
    int unpowered_steps;
    int presses;
    int64_t press_was;
    int magnet_seen;       /* version 3's magnetic sensors let go later than they catch */
    int die_seen;
    int press_off;
    /* faults to inject */
    int input_stuck[EMBOSS_INPUTS]; /* 0 works, 1 reads 0, 2 reads 1 */
    int slip_socket;
    int slip_at_press;
    int cut_power_at_press;
    int unplug_at_press;
    int64_t raise_pins_at; /* the pins rise by themselves at this carriage step */
    int close_socket;      /* or the press closes just after this motor's step */
    int64_t close_at;
    int64_t blink_at;      /* or its sensor reads wrong, once, just after it */
    int blink;             /* only the check before each step sees it */
    int stepping;
    emboss_input unplug;
    uint64_t stop_at;
    int feeding_at_stop;
    uint64_t moved_at;   /* the first pulse since this was last cleared */
    uint64_t late_ticks; /* how late the interrupt may run */
    int spoil_to;   /* damage the message after this many more, on its way to the Spider */
    int spoil_op;   /* damage the next message of this kind to the Spider */
    int spoil_from; /* and on its way back */
    int spoil_status; /* damage the next status with this job state, plus one */
    /* If set, these stand in for the page sender above. */
    void *user;
    void (*tick)(struct sim *s);
    void (*answer)(struct sim *s, const uint8_t *data, size_t len);
} sim;

extern int failures;

void expect(int ok, const char *message);
void set_power(sim *s, uint32_t mv);
/* What the ESP32-S3 sends. Each call is one whole message. */
void to_spider(void *user, const uint8_t *data, size_t len);
void start(sim *s, void (*speeds)(emboss_machine_config *));
void run_us(sim *s, uint64_t us);
void expect_page(const sim *s, int page, const char *text, const char *message);
void expect_safe(const sim *s, const char *message);

#endif /* EMBOSS_SIM_H */
