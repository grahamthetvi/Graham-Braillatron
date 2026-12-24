#include "emboss_machine.h"
#include "emboss_radio.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
#define CLEAR_HALF 631  /* pins truly out of the paper */
#define NOTCH_HALF 586
#define WHEEL_NOTCH 42
#define SWITCH_AT 80    /* the carriage switch, in steps from X = 0 */
#define PIPE 8192u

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
    /* faults to inject */
    int input_stuck[EMBOSS_INPUTS]; /* 0 works, 1 reads 0, 2 reads 1 */
    int slip_socket;
    int slip_at_press;
    int cut_power_at_press;
    int unplug_at_press;
    int64_t raise_pins_at; /* the pins rise by themselves at this carriage step */
    emboss_input unplug;
    uint64_t stop_at;
    int feeding_at_stop;
    uint64_t moved_at;   /* the first pulse since this was last cleared */
    uint64_t late_ticks; /* how late the interrupt may run */
} sim;

static int failures = 0;

static void expect(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static int64_t wrap(int64_t n)
{
    int64_t turn = EMBOSS_STEPS_PRESS_TURN;

    n = ((n % turn) + turn) % turn;
    return n > turn / 2 ? n - turn : n;
}

/* ------------------------------------------------------------ the machine */

static void drop_dots(sim *s, uint8_t socket, int64_t from_centre_um)
{
    static const uint8_t pattern_of_face[8] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x7, 0x5, 0x6};
    int64_t angle = (wrap(s->at[socket]) + EMBOSS_STEPS_PRESS_TURN) % EMBOSS_STEPS_PRESS_TURN;
    int64_t face = (angle + 200) / 400 % 8;
    double x_um = (double)s->at[EMBOSS_STEPS_SOCKET_X] * 12.5 + (double)from_centre_um -
                  EMBOSSER_WHEEL_SPACING_UM / 2 + EMBOSSER_COLUMN_PITCH_UM;
    double y_um = (double)s->at[EMBOSS_STEPS_SOCKET_Y] * EMBOSS_STEPS_Y_ROTATION_UM / 3200.0;
    double column = x_um / 500.0; /* cells are 12 of these, columns 5 apart */
    int64_t near = llround(column);
    int64_t page = (int64_t)floor((y_um + 1000) / EMBOSSER_PAGE_LENGTH_UM);
    double line = (y_um - (double)page * EMBOSSER_PAGE_LENGTH_UM) / BRAILLATRON_LINE_ADVANCE_UM;
    int64_t row = llround(line);
    uint8_t pattern = pattern_of_face[face];

    if (pattern == 0) {
        return;
    }
    /* Within 0.1 mm and 1 degree, on a real column of a real cell. */
    if (llabs(angle - face * 400) > 9 || fabs(column - (double)near) > 0.2 || near < 0 ||
        near / 12 >= EMBOSSER_LINE_CELLS || (near % 12 != 0 && near % 12 != 5) ||
        fabs(line - (double)row) > 0.01 || row < 0 || row >= EMBOSSER_PAGE_LINES || page < 0 ||
        page >= PAGES) {
        s->bad_dots++;
        return;
    }
    s->cells[page][row][near / 12] |= near % 12 == 0 ? pattern : (uint8_t)(pattern << 3);
}

static int pins_out(const sim *s)
{
    return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_PRESS])) <= CLEAR_HALF;
}

static void driver_forget(sim *s)
{
    int i;

    for (i = 0; i < (int)EMBOSS_SOCKETS; i++) {
        memset(s->driver[i].reg, 0, sizeof s->driver[i].reg);
        s->driver[i].reg[0x01] = 1; /* it says it was reset */
        s->driver[i].count = 0;
    }
}

static void set_power(sim *s, uint32_t mv)
{
    if (mv < 5000 && s->mv >= 5000) {
        driver_forget(s);
        s->stop_at = s->now;
        s->feeding_at_stop = s->machine.motion.axis[EMBOSS_STEPS_SOCKET_Y].active;
    }
    s->mv = mv;
}

static void hal_step(void *user, uint8_t socket, int level)
{
    sim *s = user;
    uint64_t gap;
    int64_t press;

    if (level == s->level[socket]) {
        return;
    }
    s->level[socket] = level;
    if (!level) {
        return;
    }
    s->steps[socket]++;
    if (s->moved_at == 0) {
        s->moved_at = s->now;
    }
    gap = s->now - s->last_step[socket];
    s->last_step[socket] = s->now;
    if (s->least_gap[socket] == 0 || gap < s->least_gap[socket]) {
        s->least_gap[socket] = gap;
    }
    if (!s->enabled || s->mv < 5000) {
        if (s->mv < 5000 && s->now - s->stop_at > 1000u * TICK) {
            s->unpowered_steps++; /* more than 1 ms after motor power went */
        }
        return;
    }
    if (((s->driver[socket].reg[0x6C] >> 24) & 0xFu) != 4u) {
        s->bad_dots++; /* not at 16 microsteps */
    }
    if (socket != EMBOSS_STEPS_SOCKET_PRESS) {
        if (socket == EMBOSS_STEPS_SOCKET_X && s->raise_pins_at == s->steps[socket]) {
            s->at[EMBOSS_STEPS_SOCKET_PRESS] += 1000;
        }
        s->moved_in_paper += !pins_out(s);
        s->at[socket] += s->forward[socket] ? 1 : -1;
        return;
    }
    press = s->at[socket] += s->forward[socket] ? 1 : -1;
    if (llabs(wrap(press)) == 1600 && press > s->press_was) {
        s->presses++;
        drop_dots(s, EMBOSS_STEPS_SOCKET_WHEEL_A, -EMBOSSER_WHEEL_SPACING_UM / 2);
        drop_dots(s, EMBOSS_STEPS_SOCKET_WHEEL_B, EMBOSSER_WHEEL_SPACING_UM / 2);
        if (s->slip_at_press == s->presses) {
            s->at[s->slip_socket] -= 64; /* four full steps */
        }
        if (s->cut_power_at_press == s->presses) {
            set_power(s, 0);
        }
        if (s->unplug_at_press == s->presses) {
            s->input_stuck[s->unplug] = s->unplug == EMBOSS_INPUT_HOME_SWITCH ? 2 : 1;
        }
    }
    s->press_was = press;
}

/* --------------------------------------------------------------- the wires */

static uint32_t hal_ticks(void *user)
{
    return (uint32_t)(((sim *)user)->now + 0xFFF00000u); /* wraps during every run */
}

static uint64_t hal_now_us(void *user)
{
    return ((sim *)user)->now / TICK;
}

static void hal_set_alarm(void *user, uint8_t socket, uint32_t tick)
{
    sim *s = user;
    int32_t wait = (int32_t)(tick - hal_ticks(s));

    s->alarm_on[socket] = 1;
    s->alarm_at[socket] = s->now + (wait > 0 ? (uint64_t)wait : 0u);
}

static void hal_clear_alarm(void *user, uint8_t socket)
{
    ((sim *)user)->alarm_on[socket] = 0;
}

static void hal_direction(void *user, uint8_t socket, int forward)
{
    ((sim *)user)->forward[socket] = forward;
}

static void hal_enable(void *user, int on)
{
    sim *s = user;

    s->enabled = on;
    s->times_enabled += on;
}

static int hal_input(void *user, emboss_input which)
{
    sim *s = user;

    if (s->input_stuck[which] != 0) {
        return s->input_stuck[which] - 1;
    }
    switch (which) {
    case EMBOSS_INPUT_WHEEL_A:
        return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_WHEEL_A])) <= WHEEL_NOTCH;
    case EMBOSS_INPUT_WHEEL_B:
        return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_WHEEL_B])) <= WHEEL_NOTCH;
    case EMBOSS_INPUT_PINS_CLEAR:
        return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_PRESS])) <= NOTCH_HALF;
    case EMBOSS_INPUT_HOME_SWITCH:
        return s->at[EMBOSS_STEPS_SOCKET_X] <= SWITCH_AT;
    default:
        return 1; /* paper */
    }
}

static uint32_t hal_supply(void *user)
{
    return ((sim *)user)->mv;
}

static void to_spider(void *user, const uint8_t *data, size_t len)
{
    sim *s = user;
    size_t i;

    for (i = 0; i < len && !s->link_cut; i++) {
        expect(s->pipe_in - s->pipe_out < PIPE, "the wire holds what was sent");
        s->pipe[s->pipe_in++ % PIPE] = data[i];
    }
}

static size_t hal_link_read(void *user, uint8_t *data, size_t len)
{
    sim *s = user;
    size_t n = 0;

    while (n < len && s->pipe_out < s->pipe_in && s->now >= s->pipe_at) {
        data[n++] = s->pipe[s->pipe_out++ % PIPE];
        s->pipe_at = (s->pipe_at + IDLE_TICKS * 4 < s->now ? s->now : s->pipe_at) + BYTE_TICKS;
    }
    return n;
}

static void hal_link_write(void *user, const uint8_t *data, size_t len)
{
    sim *s = user;
    size_t i;

    for (i = 0; i < len; i++) {
        uint8_t opcode = 0;
        uint8_t payload[EMBOSS_LINK_MAX_PAYLOAD] = {0};
        uint8_t got = 0;

        if (embosser_link_parser_feed(&s->back, data[i], &opcode, payload, &got) &&
            opcode == EMBOSS_LINK_OP_STATUS) {
            s->state = (braillatron_job_state)payload[0];
            s->fault = (braillatron_fault_reason)payload[1];
            s->done += s->state == BRAILLATRON_JOB_DONE;
            if (!s->link_cut) {
                emboss_radio_on_status(&s->radio, s->state, s->fault);
            }
        }
    }
}

static int hal_driver(void *user, uint8_t socket, const uint8_t *data, size_t len, uint8_t *reply,
                      size_t want)
{
    sim *s = user;
    pretend_driver *d = &s->driver[socket];
    uint32_t value;

    expect(!emboss_motion_moving(&s->machine.motion), "drivers are set up only at rest");
    s->now += (len + want) * 250u * TICK;
    if (d->dead || s->mv < 5000 || data[len - 1] != tmc2209_crc(data, len - 1)) {
        return 0;
    }
    if (len == TMC2209_WRITE_BYTES) {
        uint8_t reg = data[2] & 0x7Fu;

        if (d->drop > 0) {
            d->drop--;
            return 1;
        }
        if (d->lose_reg != 0 && d->lose_reg == reg) {
            d->lose_reg = 0;
            return 1;
        }
        value = ((uint32_t)data[3] << 24) | ((uint32_t)data[4] << 16) | ((uint32_t)data[5] << 8) |
                data[6];
        d->reg[reg] = reg == 0x01 ? d->reg[reg] & ~value : value; /* GSTAT: write 1 to clear */
        d->count++;
        return 1;
    }
    value = data[2] == 0x02 ? d->count : d->reg[data[2]];
    reply[0] = 0x05;
    reply[1] = 0xFF;
    reply[2] = data[2];
    reply[3] = (uint8_t)(value >> 24);
    reply[4] = (uint8_t)(value >> 16);
    reply[5] = (uint8_t)(value >> 8);
    reply[6] = (uint8_t)value;
    reply[7] = tmc2209_crc(reply, 7);
    return want == TMC2209_REPLY_BYTES;
}

static void hal_lock(void *user)
{
    ((sim *)user)->locked++;
}

static void hal_unlock(void *user)
{
    ((sim *)user)->locked--;
}

static void hal_idle(void *user)
{
    sim *s = user;
    uint64_t end = s->now + IDLE_TICKS;

    expect(s->locked == 0, "alarms are never left held off");
    for (;;) {
        int next = -1;
        int i;

        for (i = 0; i < (int)EMBOSS_SOCKETS; i++) {
            if (s->alarm_on[i] && s->alarm_at[i] <= end &&
                (next < 0 || s->alarm_at[i] < s->alarm_at[next])) {
                next = i;
            }
        }
        if (next < 0) {
            break;
        }
        if (s->alarm_at[next] > s->now) {
            s->now = s->alarm_at[next];
        }
        if (s->late_ticks != 0) {
            s->now += (uint64_t)rand() % s->late_ticks;
        }
        s->alarm_on[next] = 0;
        emboss_motion_alarm(&s->machine.motion, (uint8_t)next);
    }
    if (s->now < end) {
        s->now = end;
    }
    if (s->beating && s->now >= s->beat_at) {
        s->beat_at = s->now + 250000u * TICK;
        emboss_radio_heartbeat(&s->radio);
    }
}

/* ---------------------------------------------------------------- helpers */

static void start(sim *s, void (*speeds)(emboss_machine_config *))
{
    emboss_machine_config config;
    emboss_hal hal = {.user = s,
                      .ticks = hal_ticks,
                      .now_us = hal_now_us,
                      .set_alarm = hal_set_alarm,
                      .clear_alarm = hal_clear_alarm,
                      .step = hal_step,
                      .direction = hal_direction,
                      .enable = hal_enable,
                      .input = hal_input,
                      .supply_mv = hal_supply,
                      .link_read = hal_link_read,
                      .link_write = hal_link_write,
                      .driver = hal_driver,
                      .lock = hal_lock,
                      .unlock = hal_unlock,
                      .idle = hal_idle};

    memset(s, 0, sizeof *s);
    s->mv = 24000;
    driver_forget(s);
    s->at[EMBOSS_STEPS_SOCKET_X] = 9000;
    s->at[EMBOSS_STEPS_SOCKET_WHEEL_A] = 1234;
    s->at[EMBOSS_STEPS_SOCKET_WHEEL_B] = -20; /* starts inside its notch */
    s->at[EMBOSS_STEPS_SOCKET_PRESS] = 1700;  /* the pins are through the paper */
    s->beating = 1;
    s->late_ticks = 20;
    embosser_link_parser_init(&s->back);
    emboss_radio_init(&s->radio, to_spider, s);
    speeds(&config);
    emboss_machine_init(&s->machine, &config, &hal);
}

static void run_us(sim *s, uint64_t us)
{
    uint64_t end = s->now + us * TICK;

    while (s->now < end) {
        emboss_machine_run(&s->machine);
    }
}

static void press_go(sim *s)
{
    emboss_radio_resume(&s->radio);
}

static void send(sim *s, const char *text)
{
    size_t len = strlen(text);
    size_t sent = 0;
    uint64_t end = s->now + 3000ull * 1000000u * TICK;

    while (sent < len && s->now < end && s->state != BRAILLATRON_JOB_FAULT) {
        sent += emboss_radio_feed(&s->radio, (const uint8_t *)text + sent, len - sent);
        emboss_machine_run(&s->machine);
    }
}

/* Until the job is done, or it stopped with a fault. */
static void finish(sim *s, int done)
{
    uint64_t end = s->now + 1000ull * 1000000u * TICK;

    while (s->done < done && s->state != BRAILLATRON_JOB_FAULT && s->now < end) {
        emboss_machine_run(&s->machine);
    }
}

static void ready(sim *s, void (*speeds)(emboss_machine_config *))
{
    start(s, speeds);
    run_us(s, 1000000);
    press_go(s);
    run_us(s, 500000);
    expect(s->state == BRAILLATRON_JOB_IDLE, "Go makes it ready");
}

static void expect_page(const sim *s, int page, const char *text, const char *message)
{
    uint8_t want[EMBOSSER_PAGE_LINES][EMBOSSER_LINE_CELLS];
    int line = 0;
    int cell = 0;

    memset(want, 0, sizeof want);
    for (; *text != '\0' && *text != '\f'; text++) {
        if (*text == '\n') {
            line++;
            cell = 0;
        } else {
            (void)braillatron_brf_ascii_to_dot_mask(*text, &want[line][cell++]);
        }
    }
    expect(memcmp(want, s->cells[page], sizeof want) == 0, message);
}

static void expect_safe(const sim *s, const char *message)
{
    char line[160];

    (void)snprintf(line, sizeof line, "%s: nothing moves while the pins are in the paper", message);
    expect(s->moved_in_paper == 0, line);
    (void)snprintf(line, sizeof line, "%s: no pulses 1 ms after motor power goes", message);
    expect(s->unpowered_steps == 0, line);
}

static const char text_line[] = "! /UD5T R1D ! PAGE AL\\D & ?5 WROT\n";
static const char full_line[] = "=================================\n";
static char page_text[27 * 34 + 2];

static void make_page(void)
{
    int i;

    page_text[0] = '\0';
    for (i = 0; i < EMBOSSER_PAGE_LINES; i++) {
        strcat(page_text, i % 3 == 2 ? full_line : text_line);
    }
    strcat(page_text, "\f");
}

/* ------------------------------------------------------------------ tests */

static void test_plan(void)
{
    static const struct {
        int32_t steps;
        uint32_t accel;
        uint32_t speed;
    } moves[] = {{480, 1120000, 48000}, {17280, 1120000, 48000}, {1600, 4000000, 80000},
                 {1, 1000000, 1000},    {28160, 400000, 20000},  {18800, 160000, 3200}};
    size_t m;

    for (m = 0; m < sizeof moves / sizeof moves[0]; m++) {
        emboss_plan plan;
        float last = 0.0f;
        int ramp = 0;
        int32_t i;
        double want = emboss_cycle_move_us(moves[m].steps, moves[m].accel, moves[m].speed);

        emboss_plan_move(&plan, moves[m].steps, moves[m].accel, moves[m].speed);
        expect(fabs((double)plan.t / TICK - want) < want * 0.001 + 2, "a move takes its time");
        for (i = 0; i < moves[m].steps; i++) {
            float t = emboss_plan_time(&plan, &ramp, 0.5f + (float)i);

            if (i > 0 && t - last < 0.99f * 1e7f / (float)moves[m].speed - 4.0f) {
                expect(0, "no step comes sooner than the top speed allows");
                break;
            }
            last = t;
        }
        expect(last < plan.t, "the last step comes before the end");
    }
}

static void test_driver_frames(void)
{
    uint8_t frame[TMC2209_WRITE_BYTES];
    uint32_t value = 0;
    /* Made with Klipper's own checksum code, for comparison. */
    static const uint8_t read_gconf[] = {0x05, 0x00, 0x00, 0x48};
    static const uint8_t write_ihold[] = {0x05, 0x00, 0x90, 0x00, 0x08, 0x12, 0x09, 0xF8};

    tmc2209_read_frame(frame, 0x00);
    expect(memcmp(frame, read_gconf, 4) == 0, "a read message is right");
    tmc2209_write_frame(frame, 0x10, 0x00081209);
    expect(memcmp(frame, write_ihold, 8) == 0, "a write message is right");
    frame[1] = 0xFF;
    frame[2] = 0x10;
    frame[7] = tmc2209_crc(frame, 7);
    expect(tmc2209_reply(frame, 0x10, &value) && value == 0x00081209, "a reply is read");
    frame[5] ^= 1;
    expect(!tmc2209_reply(frame, 0x10, &value), "a damaged reply is refused");
    expect(tmc2209_current_ma(tmc2209_current(1050, 110, 0), 110, 0) <= 1050, "never too much current");
    expect(tmc2209_current_ma(tmc2209_current(1050, 110, 0), 110, 0) > 950, "and close to it");
    expect(tmc2209_current_ma(tmc2209_current(560, 110, 1), 110, 1) > 520, "small motors too");
}

static void test_no_go_no_motion(void)
{
    static sim s;

    start(&s, emboss_machine_design);
    run_us(&s, 60000000);
    expect(s.times_enabled == 0, "the motors are not even switched on before Go");
    expect(!s.enabled && s.steps[3] + s.steps[4] + s.steps[5] + s.steps[6] + s.steps[7] == 0,
           "switching on moves nothing until Go");
    expect((s.driver[7].reg[0x00] & 4u) != 0 && (s.driver[3].reg[0x00] & 4u) != 0,
           "press and carriage use SpreadCycle");
}

static double page_at(void (*speeds)(emboss_machine_config *), const char *name)
{
    static sim s;
    uint64_t begin;
    double line;
    int i;

    ready(&s, speeds);
    begin = s.now;
    send(&s, page_text);
    press_go(&s); /* Go again, once it is already under way, changes nothing */
    while (s.steps[EMBOSS_STEPS_SOCKET_PRESS] == 0) {
        emboss_machine_run(&s.machine);
    }
    expect(s.moved_at - begin > 1000000u * TICK, "it waits a second before the first move");
    while (s.steps[EMBOSS_STEPS_SOCKET_Y] == 0 && s.state != BRAILLATRON_JOB_FAULT) {
        emboss_machine_run(&s.machine);
    }
    begin = s.now;
    while (s.steps[EMBOSS_STEPS_SOCKET_Y] < 27 * 1007 && s.state != BRAILLATRON_JOB_FAULT) {
        emboss_machine_run(&s.machine);
    }
    line = (double)(s.now - begin) / TICK / 1e6 / 26;
    finish(&s, 1);
    expect(s.done == 1, "the page is done");
    expect_page(&s, 0, page_text, "a whole page reads back");
    expect(s.bad_dots == 0, "no dot is off its place");
    expect_safe(&s, name);
    for (i = EMBOSS_STEPS_SOCKET_X; i <= (int)EMBOSS_STEPS_SOCKET_WHEEL_B; i++) {
        uint32_t top = i == 3   ? s.machine.config.timing.x_speed
                       : i == 4 ? s.machine.config.timing.y_speed
                                : s.machine.config.timing.wheel_speed;

        /* An alarm can wait for up to four others, each up to late_ticks late. */
        expect((double)s.least_gap[i] > 1e7 / top - 5.0 * (double)s.late_ticks,
               "no motor is stepped too fast");
    }
    expect(s.at[EMBOSS_STEPS_SOCKET_Y] == llround(279400.0 / 31750.0 * 3200.0),
           "a page is exactly 279.4 mm");
    return line;
}

static void test_page(void)
{
    double fast = page_at(emboss_machine_design, "design speed");
    double slow = page_at(emboss_machine_slow, "slow speed");

    printf("  a line, over a whole page: %.2f s at design speed, %.2f s at slow speed\n", fast, slow);
    expect(fast < 5.0, "a line takes under 5 seconds at design speed");
}

/* Stop at 60 moments of a page. Nothing until Go, then the whole page again. */
static void test_stop(int moment)
{
    static sim s;
    uint64_t go;

    ready(&s, emboss_machine_design);
    send(&s, page_text);
    run_us(&s, 1500000 + (uint64_t)moment * 1977777u);
    set_power(&s, 0);
    run_us(&s, 1000);
    expect(!s.enabled && s.state == BRAILLATRON_JOB_FAULT &&
               s.fault == BRAILLATRON_PRINT_FAULT_SAFETY,
           "Stop is a safety fault within 1 ms");
    press_go(&s); /* Go with the power off does nothing */
    run_us(&s, 2000000);
    s.moved_at = 0;
    set_power(&s, 24000);
    run_us(&s, moment == 0 ? 60000000 : 3000000);
    expect(s.moved_at == 0 && !s.enabled, "power coming back moves nothing until Go");
    go = s.now;
    press_go(&s);
    run_us(&s, 500000);
    finish(&s, 1);
    expect(s.moved_at - go >= 1000000u * TICK && s.moved_at - go < 3000000u * TICK,
           "Go gives a second of warning, then moves");
    expect(s.done == 1, "the page is finished after Go");
    /* A stop while the paper moves loses the top of the page. That is known. */
    if (!s.feeding_at_stop) {
        expect_page(&s, s.at[EMBOSS_STEPS_SOCKET_Y] > 40000 ? 1 : 0, page_text,
                    "the whole page is printed again");
        expect(s.bad_dots == 0, "and no dot is off its place");
    }
    expect_safe(&s, "Stop");
}

static void test_stop_early(void)
{
    int i;

    for (i = 0; i < 20; i++) {
        test_stop(i);
    }
}

static void test_stop_middle(void)
{
    int i;

    for (i = 20; i < 40; i++) {
        test_stop(i);
    }
}

static void test_stop_late(void)
{
    int i;

    for (i = 40; i < 60; i++) {
        test_stop(i);
    }
}

static void test_link_unplugged(void)
{
    static sim s;
    int64_t before;

    ready(&s, emboss_machine_design);
    send(&s, page_text);
    run_us(&s, 9000000);
    s.link_cut = 1;
    run_us(&s, 1100000);
    before = s.steps[EMBOSS_STEPS_SOCKET_PRESS];
    expect(!s.enabled && s.fault == BRAILLATRON_PRINT_FAULT_SAFETY,
           "unplugging the link stops the motors in about a second");
    run_us(&s, 10000000);
    expect(before == s.steps[EMBOSS_STEPS_SOCKET_PRESS], "and they stay stopped");
    expect_safe(&s, "link");
}

static void test_sensors(void)
{
    static sim s;
    int which;

    for (which = EMBOSS_INPUT_WHEEL_A; which <= EMBOSS_INPUT_HOME_SWITCH; which++) {
        /* Unplugged from the start: homing must not succeed. */
        ready(&s, emboss_machine_design);
        s.input_stuck[which] = which == EMBOSS_INPUT_HOME_SWITCH ? 2 : 1;
        send(&s, text_line);
        run_us(&s, 30000000);
        expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && !s.enabled,
               "an unplugged sensor stops the homing");
        if (which == EMBOSS_INPUT_PINS_CLEAR) {
            expect(s.steps[3] + s.steps[4] + s.steps[5] + s.steps[6] == 0,
                   "with no press sensor, only the press may move");
        }
        expect_safe(&s, "unplugged at the start");
        /* Shorted the other way. */
        ready(&s, emboss_machine_design);
        s.input_stuck[which] = which == EMBOSS_INPUT_HOME_SWITCH ? 1 : 2;
        send(&s, text_line);
        run_us(&s, 30000000);
        expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && !s.enabled,
               "a shorted sensor stops the homing");
        expect(llabs(s.at[EMBOSS_STEPS_SOCKET_X] - 9000) <= 18800 + 40,
               "the carriage gives up looking for its switch");
        /* Pulled out in the middle of a line. */
        ready(&s, emboss_machine_design);
        s.unplug = (emboss_input)which;
        s.unplug_at_press = 9;
        send(&s, text_line);
        run_us(&s, 30000000);
        expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && !s.enabled,
               "a sensor pulled out in a line stops the job");
        expect_safe(&s, "pulled out in a line");
        if (which == EMBOSS_INPUT_PINS_CLEAR) {
            expect(s.presses <= 10, "the press sensor stops it at that press");
        }
    }
    ready(&s, emboss_machine_design);
    s.input_stuck[EMBOSS_INPUT_PAPER] = 1;
    run_us(&s, 100000);
    send(&s, text_line);
    run_us(&s, 5000000);
    expect(s.fault == BRAILLATRON_PRINT_FAULT_PAPER && s.steps[4] == 0,
           "an unplugged paper sensor reads as no paper");
}

/* The pins rise by themselves while the carriage looks for its switch. */
static void test_pins_rise(void)
{
    static sim s;

    ready(&s, emboss_machine_design);
    s.raise_pins_at = 500;
    send(&s, text_line);
    run_us(&s, 20000000);
    expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && !s.enabled, "pins that rise stop the job");
    expect(s.moved_in_paper <= 3, "and the carriage stops within three steps");
}

static void test_slips(void)
{
    static sim s;
    uint8_t socket;

    for (socket = EMBOSS_STEPS_SOCKET_X; socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        if (socket == EMBOSS_STEPS_SOCKET_Y) {
            continue; /* nothing senses the paper's position */
        }
        ready(&s, emboss_machine_design);
        s.slip_socket = socket;
        s.slip_at_press = 12;
        send(&s, text_line);
        send(&s, text_line);
        run_us(&s, 20000000);
        expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION, "a slipped motor stops the job");
        expect(s.at[EMBOSS_STEPS_SOCKET_Y] < 1007, "before the next line");
        press_go(&s);
        run_us(&s, 500000);
        emboss_radio_finish(&s.radio);
        finish(&s, 1);
        expect_page(&s, 1, "! /UD5T R1D ! PAGE AL\\D & ?5 WROT\n! /UD5T R1D ! PAGE AL\\D & ?5 WROT",
                    "and Go prints it again on a fresh sheet");
        expect_safe(&s, "slip");
    }
}

static void test_drivers(void)
{
    static sim s;

    start(&s, emboss_machine_design);
    s.driver[6].dead = 1;
    run_us(&s, 2000000);
    press_go(&s);
    run_us(&s, 5000000);
    expect(s.state == BRAILLATRON_JOB_FAULT && !s.enabled, "a missing driver keeps the motors off");
    s.driver[6].dead = 0;
    s.driver[5].drop = 2;
    run_us(&s, 2000000);
    press_go(&s);
    run_us(&s, 500000);
    expect(s.state == BRAILLATRON_JOB_IDLE, "a lost setting is sent again");
    s.driver[4].reg[0x01] = 1; /* it was reset, and nobody noticed */
    send(&s, text_line);
    run_us(&s, 5000000);
    expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && s.steps[7] == 0,
           "a driver that lost its settings is found before homing");

    start(&s, emboss_machine_design);
    s.driver[7].lose_reg = 0x10;
    run_us(&s, 1000000);
    expect(s.machine.powered && (s.driver[7].reg[0x10] & 0x1F00u) != 0,
           "one lost message does not leave the press without its current");
}

static void test_idle_current(void)
{
    static sim s;
    uint32_t held;

    ready(&s, emboss_machine_design);
    send(&s, page_text);
    finish(&s, 1);
    held = s.driver[7].reg[0x10] & 31u;
    run_us(&s, 59000000);
    expect((s.driver[7].reg[0x10] & 31u) == held, "holding current stays up for a minute");
    run_us(&s, 2000000);
    expect((s.driver[7].reg[0x10] & 31u) < held, "and then goes down");
    s.done = 0;
    send(&s, page_text);
    run_us(&s, 1000000);
    expect((s.driver[7].reg[0x10] & 31u) == held, "and is back before the next move");
    finish(&s, 1);
    expect_page(&s, 1, page_text, "the next page is right");
}

static void test_cancel(void)
{
    static sim s;
    int presses;

    ready(&s, emboss_machine_design);
    send(&s, page_text);
    run_us(&s, 12000000);
    emboss_radio_cancel(&s.radio);
    run_us(&s, 300000);
    presses = s.presses;
    run_us(&s, 5000000);
    expect(s.presses == presses, "cancel stops a page that has already been sent");
    s.done = 0;
    send(&s, page_text);
    finish(&s, 1);
    expect_page(&s, 1, page_text, "the next job starts on a fresh sheet");
    expect_safe(&s, "cancel");
}

static void test_too_much(void)
{
    static sim s;
    uint8_t frame[16];
    uint8_t mask = 1;
    size_t n = embosser_link_encode(frame, sizeof frame, EMBOSS_LINK_OP_CELL, &mask, 1);
    int i;

    ready(&s, emboss_machine_design);
    for (i = 0; i < 1300; i++) {
        to_spider(&s, frame, n);
    }
    run_us(&s, 2000000);
    expect(s.fault == BRAILLATRON_PRINT_FAULT_OVERFLOW, "more than a page is an overflow fault");
}

int main(int argc, char **argv)
{
    static void (*const tests[])(void) = {
        test_plan,        test_driver_frames,  test_no_go_no_motion, test_page,
        test_stop_early,  test_stop_middle,    test_stop_late,       test_link_unplugged,
        test_sensors,     test_slips,          test_drivers,         test_idle_current,
        test_cancel,      test_too_much,       test_pins_rise};
    int only = argc > 1 ? atoi(argv[1]) : -1;
    int i;

    make_page();
    for (i = 0; i < (int)(sizeof tests / sizeof tests[0]); i++) {
        if (only < 0 || only == i) {
            tests[i]();
        }
    }
    if (failures != 0) {
        fprintf(stderr, "emboss_machine_test: %d failed\n", failures);
        return 1;
    }
    printf("emboss_machine_test: ok\n");
    return 0;
}
