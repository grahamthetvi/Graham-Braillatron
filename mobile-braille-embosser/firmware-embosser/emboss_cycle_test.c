#include "emboss_cycle.h"

#include <stdio.h>
#include <string.h>

/*
 * A pretend machine with a clock. The press really rises and falls, moves take
 * time, and the sensors can lie. Two things are checked against what the
 * machine is truly doing, not against what its sensors say:
 *
 *   - nothing moves while the pins may be in the paper
 *   - the dots on the sheet read back as the text that was sent
 */
#define TICK_US 250u
#define SHEET_LINES 60
#define SHEET_CELLS 40
#define TRIP_UM 2000 /* where the carriage switch closes */
#define SOCKETS 8

typedef struct machine {
    uint64_t now_us;
    uint64_t end_us[SOCKETS];
    int64_t at[SOCKETS];     /* true position, in steps */
    int64_t sent[SOCKETS];   /* what the firmware believes */
    uint64_t leave_us;       /* the pins leave the clear part of the turn */
    uint64_t top_us;         /* dots are made */
    uint64_t back_us;        /* the pins are clear again */
    int turning;
    int marked;
    int presses;
    int homes;
    int trip_known;
    int32_t trip_um;
    uint64_t first_move_us;
    uint8_t cells[SHEET_LINES][SHEET_CELLS];
    int moved_in_paper;
    int bad_dots;
    /* faults to inject */
    int clear_stuck;         /* 0 works, 1 always clear, -1 unplugged */
    int press_stalls_at;     /* this press never rises, counting from 1 */
    int early_at;            /* this press rises at once */
    int slip_at;             /* the carriage slips four full steps before this press */
    int wheel_slip_at;       /* wheel A slips before this press */
    int slow_at;             /* the carriage takes too long before this press */
    int stop_at;             /* someone hits Stop during this press */
    int trip_missing;
    emboss_pipeline *pipeline;
} machine;

static int failures = 0;

static void expect_true(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static int64_t wrap(int64_t steps, int64_t turn)
{
    return ((steps % turn) + turn) % turn;
}

static void drop_dots(machine *m, uint8_t socket, int64_t wheel_centre_um)
{
    static const uint8_t pattern_of_face[8] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x7, 0x5, 0x6};
    int64_t angle = wrap(m->at[socket], EMBOSS_STEPS_PRESS_TURN);
    int64_t x_um = m->at[EMBOSS_STEPS_SOCKET_X] * EMBOSS_STEPS_X_ROTATION_UM / 3200;
    int64_t y_um = m->at[EMBOSS_STEPS_SOCKET_Y] * EMBOSS_STEPS_Y_ROTATION_UM / 3200;
    int64_t from_first = x_um + wheel_centre_um - (EMBOSSER_WHEEL_SPACING_UM / 2) +
                         EMBOSSER_COLUMN_PITCH_UM;
    int64_t line = (y_um / EMBOSSER_PAGE_LENGTH_UM) * EMBOSSER_PAGE_LINES +
                   (y_um % EMBOSSER_PAGE_LENGTH_UM + 5000) / BRAILLATRON_LINE_ADVANCE_UM;
    int64_t cell = from_first / BRAILLATRON_CELL_PITCH_UM;
    int64_t rest = from_first % BRAILLATRON_CELL_PITCH_UM;
    uint8_t pattern = pattern_of_face[(angle + 200) / 400 % 8];

    if (pattern == 0) {
        return;
    }
    if (angle % 400 != 0 || from_first < 0 || cell >= SHEET_CELLS || line >= SHEET_LINES ||
        (rest != 0 && rest != EMBOSSER_COLUMN_PITCH_UM)) {
        m->bad_dots++;
        return;
    }
    m->cells[line][cell] |= rest == 0 ? pattern : (uint8_t)(pattern << 3);
}

static int truly_clear(const machine *m)
{
    return !m->turning || m->now_us < m->leave_us || m->now_us >= m->back_us;
}

static uint64_t board_now(void *user)
{
    return ((machine *)user)->now_us;
}

static int board_busy(void *user, uint8_t socket)
{
    machine *m = user;

    return m->now_us < m->end_us[socket];
}

static void board_wait(void *user)
{
    machine *m = user;
    uint8_t socket;

    m->now_us += TICK_US;
    if (!truly_clear(m)) {
        for (socket = EMBOSS_STEPS_SOCKET_X; socket < EMBOSS_STEPS_SOCKET_PRESS; socket++) {
            if (board_busy(m, socket)) {
                m->moved_in_paper = 1;
            }
        }
    }
    if (m->turning && !m->marked && m->now_us >= m->top_us) {
        m->marked = 1;
        if (m->stop_at == m->presses) {
            m->stop_at = 0;
            emboss_pipeline_safety_cut(m->pipeline);
            return;
        }
        drop_dots(m, EMBOSS_STEPS_SOCKET_WHEEL_A, -EMBOSSER_WHEEL_SPACING_UM / 2);
        drop_dots(m, EMBOSS_STEPS_SOCKET_WHEEL_B, EMBOSSER_WHEEL_SPACING_UM / 2);
    }
}

static void board_move(void *user, uint8_t socket, int32_t steps, uint32_t accel, uint32_t speed)
{
    machine *m = user;
    int next = m->presses + 1;
    int32_t real = steps;

    if (!truly_clear(m)) {
        m->moved_in_paper = 1;
    }
    expect_true(!board_busy(m, socket), "a move was started before the last one ended");
    if (m->first_move_us == 0) {
        m->first_move_us = m->now_us;
    }
    m->end_us[socket] = m->now_us + emboss_cycle_move_us(steps, accel, speed);
    if (socket == EMBOSS_STEPS_SOCKET_X) {
        if (m->slip_at == next) {
            m->slip_at = 0;
            real -= 64;
        }
        if (m->slow_at == next) {
            m->slow_at = 0;
            m->end_us[socket] += 60000;
        }
        if (steps < 0) {
            /* The switch closes at a true place, but is read in steps sent. */
            m->trip_known = !m->trip_missing;
            m->trip_um = (int32_t)(TRIP_UM + (m->sent[socket] - m->at[socket]) *
                                                 (EMBOSS_STEPS_X_ROTATION_UM / 3200.0));
        }
    }
    if (socket == EMBOSS_STEPS_SOCKET_WHEEL_A && m->wheel_slip_at == next) {
        m->wheel_slip_at = 0;
        real -= 64;
    }
    m->at[socket] += real;
    m->sent[socket] += steps;
}

static void board_press(void *user, uint32_t clear_us, uint32_t stroke_us)
{
    machine *m = user;

    m->presses++;
    m->turning = 1;
    m->marked = 0;
    m->leave_us = m->now_us + clear_us;
    if (m->early_at == m->presses) {
        m->early_at = 0;
        m->leave_us = m->now_us + 5000;
    }
    if (m->press_stalls_at == m->presses) {
        m->press_stalls_at = 0;
        m->turning = 0;
        return;
    }
    m->top_us = m->leave_us + stroke_us / 2;
    m->back_us = m->leave_us + stroke_us;
}

static int board_pins_clear(void *user)
{
    machine *m = user;

    if (m->clear_stuck != 0) {
        return m->clear_stuck > 0;
    }
    return truly_clear(m);
}

static int board_wheel_blank(void *user, uint8_t socket)
{
    machine *m = user;
    int64_t angle = wrap(m->at[socket], EMBOSS_STEPS_PRESS_TURN);

#if EMBOSSER_VERSION >= 3
    /* The shared sensor sees a magnet that has stopped where none should. */
    angle = wrap(angle - (socket == EMBOSS_STEPS_SOCKET_WHEEL_A ? 1000 : -600),
                 EMBOSS_STEPS_PRESS_TURN);
#endif
    return angle < 40 || angle > EMBOSS_STEPS_PRESS_TURN - 40;
}

#if EMBOSSER_VERSION >= 3
/* Past the magnet and back, which takes as long as two moves. */
static int board_check_wheel(void *user, uint8_t socket, uint32_t accel, uint32_t speed)
{
    machine *m = user;
    uint64_t end = m->now_us + 2 * emboss_cycle_move_us(1171, accel, speed);

    expect_true(!board_busy(m, EMBOSS_STEPS_SOCKET_WHEEL_A) &&
                    !board_busy(m, EMBOSS_STEPS_SOCKET_WHEEL_B),
                "one wheel turns at a time");
    m->end_us[socket] = end;
    while (m->now_us < end) {
        board_wait(m);
    }
    return m->at[socket] == m->sent[socket];
}
#endif

static int board_home_trip(void *user, int32_t *x_um)
{
    machine *m = user;

    *x_um = m->trip_um;
    return m->trip_known;
}

static int board_home(void *user)
{
    machine *m = user;

    m->homes++;
    m->now_us += 1000000;
    m->turning = 0;
    m->at[EMBOSS_STEPS_SOCKET_WHEEL_A] = m->sent[EMBOSS_STEPS_SOCKET_WHEEL_A] = 0;
    m->at[EMBOSS_STEPS_SOCKET_WHEEL_B] = m->sent[EMBOSS_STEPS_SOCKET_WHEEL_B] = 0;
    m->at[EMBOSS_STEPS_SOCKET_X] = m->sent[EMBOSS_STEPS_SOCKET_X] = 0;
    m->trip_known = 1;
    m->trip_um = TRIP_UM;
    return 1;
}

static void board_enable(void *user, int enabled)
{
    machine *m = user;
    uint8_t socket;

    if (!enabled) {
        for (socket = 0; socket < SOCKETS; socket++) {
            m->end_us[socket] = m->now_us;
        }
    }
}

typedef struct bench {
    machine m;
    emboss_cycle cycle;
    emboss_pipeline pipeline;
    char status[64];
} bench;

static void setup_with(bench *b, const emboss_cycle_timing *timing)
{
    emboss_axis_drive x_drive = {EMBOSS_STEPS_X_ROTATION_UM, 200, 16};
    emboss_axis_drive y_drive = {EMBOSS_STEPS_Y_ROTATION_UM, 200, 16};
    emboss_motor motor;
    emboss_board board = {
        .user = &b->m,
        .now_us = board_now,
        .wait = board_wait,
        .move = board_move,
        .busy = board_busy,
        .press = board_press,
        .pins_clear = board_pins_clear,
        .wheel_blank = board_wheel_blank,
#if EMBOSSER_VERSION >= 3
        .check_wheel = board_check_wheel,
#endif
        .home_trip = board_home_trip,
        .home = board_home,
        .set_enable = board_enable,
    };

    memset(b, 0, sizeof *b);
    b->m.now_us = 1000000;
    b->m.pipeline = &b->pipeline;
    emboss_cycle_init(&b->cycle, &b->pipeline, &board, timing, &x_drive, &y_drive);
    emboss_cycle_as_motor(&b->cycle, &motor);
    emboss_pipeline_init(&b->pipeline, &motor, b->status, sizeof b->status);
}

static void setup(bench *b)
{
    setup_with(b, &emboss_cycle_design);
}

static void send_line(bench *b, const char *text)
{
    uint8_t mask;

    for (; *text != '\0'; text++) {
        (void)braillatron_brf_ascii_to_dot_mask(*text, &mask);
        emboss_pipeline_cell(&b->pipeline, mask);
    }
    emboss_pipeline_newline(&b->pipeline);
}

static void expect_line(const bench *b, int line, const char *text, const char *message)
{
    size_t i;

    for (i = 0; i < SHEET_CELLS; i++) {
        uint8_t want = 0;

        if (i < strlen(text)) {
            (void)braillatron_brf_ascii_to_dot_mask(text[i], &want);
        }
        if (b->m.cells[line][i] != want) {
            fprintf(stderr, "FAIL: %s: line %d cell %zu is 0x%02x, want 0x%02x\n", message, line,
                    i, b->m.cells[line][i], want);
            failures++;
            return;
        }
    }
}

static void expect_clean(const bench *b, const char *message)
{
    expect_true(strcmp(b->status, "BRFSTAT printing\n") == 0, message);
    expect_true(!b->m.moved_in_paper, "nothing moves while the pins are in the paper");
    expect_true(b->m.bad_dots == 0, "no dot is off its place");
}

static void expect_motion_fault(const bench *b, const char *message)
{
    expect_true(strcmp(b->status, "BRFSTAT fault motion\n") == 0, message);
    expect_true(!emboss_pipeline_motors_enabled(&b->pipeline), "and the motors are off");
}

static const char sample[] = "! /UD5T R1D ! PAGE AL\\D & ?5 WROT"; /* 33 cells */
static const char full[] = "=================================";

static void test_move_time(void)
{
    /* Triangle: 2 x root(480 / 1 120 000). Then a move that reaches top speed. */
    uint32_t cell = emboss_cycle_move_us(480, 1120000, 48000);
    uint32_t back = emboss_cycle_move_us(-17280, 1120000, 48000);

    expect_true(cell > 41300 && cell < 41500, "a cell takes 41 ms");
    expect_true(back > 402000 && back < 404000, "a full return takes 0.4 s");
    expect_true(emboss_cycle_move_us(0, 1120000, 48000) == 0, "no move takes no time");
}

/* From the first move to ready for the next line, the way a user would count. */
static void time_line(const char *text, const char *name)
{
    bench b;
    uint64_t us;

    setup(&b);
    send_line(&b, text);
    us = b.m.now_us - b.m.first_move_us;
    printf("  %s: %.2f s, %d presses\n", name, (double)us / 1e6, b.m.presses);
#if EMBOSSER_VERSION == 2
    expect_true(us < 5000000, "a full line takes less than 5 seconds");
#else
    /* Four more presses a line than version 2, at version 2's speeds. */
    expect_true(us < 5500000, "a full line takes about 5 seconds");
#endif
    expect_clean(&b, name);
    expect_line(&b, 0, text, name);
}

static void test_line_time(void)
{
    expect_true(strlen(sample) == EMBOSSER_LINE_CELLS, "the sample is a full line");
    expect_true(strlen(full) == EMBOSSER_LINE_CELLS, "so are the full cells");
    time_line(sample, "33 cells of text");
    time_line(full, "33 full cells");
    /* Dots 1 2 3 then dots 1: half a turn of the wheel, again and again. */
    time_line("LALALALALALALALALALALALALALALALAL", "33 cells, long wheel turns");
}

static void test_page(void)
{
    bench b;
    int line;

    setup(&b);
    for (line = 0; line < EMBOSSER_PAGE_LINES; line++) {
        send_line(&b, sample);
    }
    expect_clean(&b, "a page prints without a fault");
    emboss_pipeline_form_feed(&b.pipeline);
    send_line(&b, "NEXT");
    expect_clean(&b, "and so does the next page");
    for (line = 0; line < EMBOSSER_PAGE_LINES; line++) {
        expect_line(&b, line, sample, "every line of the page reads back");
    }
    expect_line(&b, EMBOSSER_PAGE_LINES, "NEXT", "the next page starts at its top");
    expect_true(b.m.homes == 1, "without homing again");
}

static void test_blank_and_short_lines(void)
{
    bench b;

    setup(&b);
    send_line(&b, "");
    send_line(&b, "A");
    send_line(&b, "@"); /* right column only, so the carriage never leaves home */
    send_line(&b, "     B");
    expect_clean(&b, "blank and short lines print");
    expect_line(&b, 0, "", "a blank line");
    expect_line(&b, 1, "A", "one left column");
    expect_line(&b, 2, "@", "one right column");
    expect_line(&b, 3, "     B", "leading spaces");
}

static void test_pins_sensor(void)
{
    bench b;

    setup(&b);
    b.m.clear_stuck = -1;
    send_line(&b, sample);
    expect_motion_fault(&b, "an unplugged press sensor stops the job");
    expect_true(b.m.presses == 0, "before the first press");

    setup(&b);
    emboss_pipeline_cell(&b.pipeline, 0x3F);
    b.m.clear_stuck = -1;
    emboss_pipeline_cell(&b.pipeline, 0x3F);
    expect_motion_fault(&b, "so does one unplugged in the middle of a line");

    setup(&b);
    b.m.clear_stuck = 1;
    send_line(&b, sample);
    expect_motion_fault(&b, "a sensor stuck on clear stops the job");
    expect_true(b.m.presses == 1, "at the first press");
}

static void test_missed_steps(void)
{
    bench b;

    setup(&b);
    b.m.press_stalls_at = 5;
    send_line(&b, sample);
    expect_motion_fault(&b, "a press that does not rise stops the job");
    expect_true(b.m.presses == 5, "at that press");

    setup(&b);
    b.m.early_at = 5;
    send_line(&b, sample);
    expect_motion_fault(&b, "pins that rise early stop the job");
    expect_true(b.m.presses == 5, "at that press");

    setup(&b);
    b.m.slow_at = 5;
    send_line(&b, sample);
    expect_motion_fault(&b, "a carriage that runs late stops the job");

    setup(&b);
    b.m.slip_at = 5;
    send_line(&b, sample);
    expect_motion_fault(&b, "a carriage that slipped is caught at the end of the line");
    expect_true(emboss_pipeline_page_line(&b.pipeline) == 0, "before the next line starts");

    setup(&b);
    b.m.wheel_slip_at = 8;
    send_line(&b, sample);
    expect_motion_fault(&b, "a wheel that slipped is caught by the end of the line");
    expect_true(emboss_pipeline_page_line(&b.pipeline) == 0, "before the next line starts");

    setup(&b);
    b.m.trip_missing = 1;
    send_line(&b, sample);
    expect_motion_fault(&b, "a dead carriage switch stops the job");
}

/* The sheet with the fault comes out, and a clean one is printed. */
static void test_recovery(int how)
{
    bench b;
    int at;

    setup(&b);
    send_line(&b, sample);
    at = b.m.presses + 5;
    if (how == 0) {
        b.m.press_stalls_at = at;
    } else if (how == 1) {
        b.m.stop_at = at;
    } else if (how == 2) {
        b.m.slip_at = at;
    } else {
        /* Wheel A first turns once the first cell reaches it. */
        b.m.wheel_slip_at = at - 5 + EMBOSSER_LEFT_DELAY_CELLS + 1;
    }
    send_line(&b, full);
    expect_true(emboss_pipeline_state(&b.pipeline) == BRAILLATRON_JOB_FAULT, "it stopped");
    emboss_pipeline_clear_fault(&b.pipeline);
    send_line(&b, sample);
    send_line(&b, full);
    expect_true(strcmp(b.status, "BRFSTAT printing\n") == 0, "printing goes on after the stop");
    expect_true(b.m.homes == 2, "after homing again");
    expect_line(&b, EMBOSSER_PAGE_LINES, sample, "the page starts over on a new sheet");
    expect_line(&b, EMBOSSER_PAGE_LINES + 1, full, "with every line whole");
}

/* A slow, careful setting for the bench has to work as well. */
static void test_slow_settings(void)
{
    emboss_cycle_timing slow = emboss_cycle_design;
    bench b;

    slow.x_accel /= 8;
    slow.wheel_accel /= 8;
    slow.settle_us = 100000;
    slow.min_clear_us = 400000;
    slow.stroke_us = 600000;
    setup_with(&b, &slow);
    send_line(&b, sample);
    expect_clean(&b, "a slow machine prints too");
    expect_line(&b, 0, sample, "and reads back");
}

int main(void)
{
    int how;

    test_move_time();
    test_line_time();
    test_page();
    test_blank_and_short_lines();
    test_pins_sensor();
    test_missed_steps();
    for (how = 0; how < 4; how++) {
        test_recovery(how);
    }
    test_slow_settings();

    if (failures != 0) {
        fprintf(stderr, "emboss_cycle_test: %d failure(s)\n", failures);
        return 1;
    }
    printf("emboss_cycle_test: ok\n");
    return 0;
}
