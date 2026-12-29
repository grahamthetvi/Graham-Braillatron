#include "emboss_sim.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The motor board on the pretend machine in emboss_sim. The real page code sends it files. */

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

/* One line of paper, rounded down. */
#define LINE_STEPS (EMBOSSER_VERSION == 2 ? 1007 : 251)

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
    expect(tmc2209_current_ma(tmc2209_current(850, 110, 1), 110, 1) <= 850, "never too much current");
    expect(tmc2209_current_ma(tmc2209_current(850, 110, 1), 110, 1) > 800, "and close to it");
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
    while (s.steps[EMBOSS_STEPS_SOCKET_Y] < 27 * LINE_STEPS && s.state != BRAILLATRON_JOB_FAULT) {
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
    expect(s.at[EMBOSS_STEPS_SOCKET_Y] == llround(279400.0 / EMBOSS_STEPS_Y_ROTATION_UM * 3200.0),
           "a page is exactly 279.4 mm");
    return line;
}

static void test_page(void)
{
    double fast = page_at(emboss_machine_design, "design speed");
    double slow = page_at(emboss_machine_slow, "slow speed");

    printf("  a line, over a whole page: %.2f s at design speed, %.2f s at slow speed\n", fast, slow);
#if EMBOSSER_VERSION == 2
    expect(fast < 5.0, "a line takes under 5 seconds at design speed");
#else
    expect(fast < 5.5, "a line takes about 5 seconds at version 2's design speed");
#endif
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
        expect_page(&s, s.at[EMBOSS_STEPS_SOCKET_Y] > SECOND_PAGE ? 1 : 0, page_text,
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
        expect(llabs(s.at[EMBOSS_STEPS_SOCKET_X] - 9000) <=
                   s.machine.config.homing.x_travel_um * 2 / 25 + 40,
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

/* The press closes just after a step of each motor in turn, while it is moving. */
static void test_press_closes(void)
{
    static sim s;
    int socket;
    int printing;

    for (socket = EMBOSS_STEPS_SOCKET_X; socket <= (int)EMBOSS_STEPS_SOCKET_WHEEL_B; socket++) {
        for (printing = 0; printing < 2; printing++) {
            if (socket == EMBOSS_STEPS_SOCKET_Y && !printing) {
                continue; /* the paper does not move while homing */
            }
            ready(&s, emboss_machine_design);
            s.close_socket = socket;
            s.close_at = 100;
            if (printing) {
                s.close_at = 0;
                send(&s, full_line);
                send(&s, text_line);
                while (s.presses < 3 && s.state != BRAILLATRON_JOB_FAULT) {
                    emboss_machine_run(&s.machine);
                }
                s.close_at = s.steps[socket] + 100;
            }
            send(&s, text_line);
            run_us(&s, 30000000);
            expect(s.steps[socket] >= s.close_at, "the press did close on a moving motor");
            expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && !s.enabled,
                   "a press that closes on a moving motor stops the job");
#if EMBOSSER_VERSION == 2
            expect(s.moved_in_paper <= 3 * 3, "and each motor stops within three steps");
#else
            expect(s.moved_in_paper == 0, "and nothing makes one more step with the die down");
#endif
        }
    }
}

/* One wrong reading of the press sensor in the middle of a wheel's turn. */
static void test_press_sensor_blinks(void)
{
    static sim s;
    int64_t steps;

    ready(&s, emboss_machine_design);
    send(&s, text_line);
    emboss_radio_finish(&s.radio);
    finish(&s, 1);
    steps = s.steps[EMBOSS_STEPS_SOCKET_WHEEL_B];
    ready(&s, emboss_machine_design);
    s.close_socket = EMBOSS_STEPS_SOCKET_WHEEL_B;
    s.blink_at = steps - 200;
    send(&s, text_line);
    emboss_radio_finish(&s.radio);
    finish(&s, 1);
    expect(s.blink == 0 && s.steps[EMBOSS_STEPS_SOCKET_WHEEL_B] == steps,
           "one wrong reading loses no step");
    expect(s.done == 1, "and does not stop the job");
    expect_page(&s, 0, text_line, "and the line is right");
}

/*
 * The driver chip lowers its own current, so this can only check what it was
 * told: how low, and how soon. The sums are from its data sheet, at 12 MHz.
 */
static void test_feed_motor_rests(void)
{
    static sim s;
    uint32_t reg;
    uint32_t hold;
    uint32_t run;
    double wait;
    int low;

    ready(&s, emboss_machine_design);
    send(&s, page_text);
    finish(&s, 1);
    reg = s.driver[EMBOSS_STEPS_SOCKET_Y].reg[0x10];
    hold = reg & 31u;
    run = (reg >> 8) & 31u;
    low = (s.driver[EMBOSS_STEPS_SOCKET_Y].reg[0x6C] >> 17 & 1u) != 0;
    wait = (s.driver[EMBOSS_STEPS_SOCKET_Y].reg[0x11] + (reg >> 16 & 15u) * (run - hold)) *
           262144.0 / 12e6;
    printf("  feed motor: %u mA moving, %u mA still, %.1f s after it stops\n",
           (unsigned)tmc2209_current_ma((int)run, 110, low),
           (unsigned)tmc2209_current_ma((int)hold, 110, low), wait);
    expect(2 * (hold + 1) <= run + 1, "the feed motor holds still paper with half the current");
#if EMBOSSER_VERSION >= 3
    expect(wait < 1.0, "within a second of stopping");
#endif
}

static void test_home_from_the_far_end(void)
{
    static sim s;

    ready(&s, emboss_machine_design);
    s.at[EMBOSS_STEPS_SOCKET_X] = EMBOSSER_CARRIAGE_TRAVEL_UM * 2 / 25;
    send(&s, text_line);
    emboss_radio_finish(&s.radio);
    finish(&s, 1);
    expect(s.done == 1, "it finds zero from the far end of the rail");
    expect_page(&s, 0, text_line, "and prints");
}

#if EMBOSSER_VERSION >= 3
/* Any start: each wheel's magnet near the sensor, both, neither, and in between. */
static void test_shared_sensor(void)
{
    static sim s;
    int a;
    int b;

    for (a = -200; a <= 200; a += 40) {
        for (b = -200; b <= 200; b += 40) {
            ready(&s, emboss_machine_design);
            s.at[EMBOSS_STEPS_SOCKET_WHEEL_A] = MAGNET_A + a;
            s.at[EMBOSS_STEPS_SOCKET_WHEEL_B] = MAGNET_B + b;
            send(&s, "=A");
            emboss_radio_finish(&s.radio);
            finish(&s, 1);
            if (s.done != 1) {
                fprintf(stderr, "  wheel A at %d, wheel B at %d\n", a, b);
            }
            expect(s.done == 1, "both wheels' start is found");
            expect_page(&s, 0, "=A", "and the letters are right");
            expect(s.bad_dots == 0, "with every dot in its place");
        }
    }
}

/* Each wheel slips either way, in a line that ends with both on other sides. */
static void test_wheel_slips(void)
{
    static const int slip[] = {-128, -64, 64, 128, 400, 800, 1600};
    static sim s;
    uint8_t wheel;
    size_t i;

    for (wheel = EMBOSS_STEPS_SOCKET_WHEEL_A; wheel <= EMBOSS_STEPS_SOCKET_WHEEL_B; wheel++) {
        for (i = 0; i < sizeof slip / sizeof slip[0]; i++) {
            ready(&s, emboss_machine_design);
            send(&s, text_line);
            send(&s, text_line);
            while (s.presses < 10 && s.state != BRAILLATRON_JOB_FAULT) {
                emboss_machine_run(&s.machine);
            }
            s.at[wheel] += slip[i];
            run_us(&s, 20000000);
            expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION, "a wheel that slipped stops the job");
            expect(s.at[EMBOSS_STEPS_SOCKET_Y] == 0, "before the paper feeds");
        }
    }
}

/* A press sensor set so late that the die is on the paper before it lets go. */
static void test_late_press_sensor(void)
{
    static sim s;

    ready(&s, emboss_machine_design);
    s.press_off = 700;
    send(&s, text_line);
    run_us(&s, 20000000);
    expect(s.fault == BRAILLATRON_PRINT_FAULT_MOTION && !s.enabled, "a late sensor stops the homing");
    expect(s.steps[EMBOSS_STEPS_SOCKET_X] + s.steps[EMBOSS_STEPS_SOCKET_WHEEL_A] +
                   s.steps[EMBOSS_STEPS_SOCKET_WHEEL_B] == 0,
           "before anything but the press moves");
}
#else
static void test_shared_sensor(void)
{
}

static void test_wheel_slips(void)
{
}

static void test_late_press_sensor(void)
{
}
#endif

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
        expect(s.at[EMBOSS_STEPS_SOCKET_Y] < LINE_STEPS, "before the next line");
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

/* One damaged message, in either direction, must never cost a cell or a page. */
static void test_lost_messages(void)
{
    static sim s;
    char three[sizeof text_line + 4];
    int way;
    int i;

    (void)snprintf(three, sizeof three, "%sABC", text_line);
    for (way = 0; way < 2; way++) {
        for (i = 1; i <= 44; i++) {
            int printed;

            ready(&s, emboss_machine_design);
            if (way == 0) {
                s.spoil_to = i;
            } else {
                s.spoil_from = i;
            }
            send(&s, three);
            emboss_radio_finish(&s.radio);
            while (emboss_radio_busy(&s.radio) && s.state != BRAILLATRON_JOB_FAULT &&
                   s.now < 60000000ull * TICK) {
                emboss_machine_run(&s.machine);
            }
            if (s.state == BRAILLATRON_JOB_FAULT) {
                expect(way == 0, "only a lost cell or newline needs Go");
                press_go(&s);
                run_us(&s, 500000);
                while (emboss_radio_busy(&s.radio) && s.now < 90000000ull * TICK) {
                    emboss_machine_run(&s.machine);
                }
            }
            expect(!emboss_radio_busy(&s.radio), "a lost message never hangs the job");
            printed = s.at[EMBOSS_STEPS_SOCKET_Y] > SECOND_PAGE ? 1 : 0;
            expect_page(&s, printed, three, "and the page is right");
        }
    }
    /* The three that matter most, each lost exactly when it is needed. */
    ready(&s, emboss_machine_design);
    s.spoil_status = BRAILLATRON_JOB_DONE + 1;
    send(&s, three);
    emboss_radio_finish(&s.radio);
    run_us(&s, 20000000);
    expect(s.spoil_status == 0 && !emboss_radio_busy(&s.radio), "a lost 'done' is noticed");

    ready(&s, emboss_machine_design);
    send(&s, three);
    emboss_radio_finish(&s.radio);
    run_us(&s, 6000000);
    s.spoil_status = BRAILLATRON_JOB_FAULT + 1;
    set_power(&s, 0);
    run_us(&s, 600000);
    expect(s.spoil_status == 0 && s.radio.faulted, "a lost fault is noticed");
    set_power(&s, 24000);
    run_us(&s, 1000000);
    s.beating = 0;
    press_go(&s);
    run_us(&s, 100000);
    s.spoil_to = 1; /* the heartbeat that comes just before the repeated page */
    s.beating = 1;
    run_us(&s, 30000000);
    expect(!emboss_radio_busy(&s.radio), "a page waits for a heartbeat instead of getting lost");
    expect_page(&s, 1, three, "and is printed whole");
}

int main(int argc, char **argv)
{
    static void (*const tests[])(void) = {
        test_plan,        test_driver_frames,  test_no_go_no_motion, test_page,
        test_stop_early,  test_stop_middle,    test_stop_late,       test_link_unplugged,
        test_sensors,     test_slips,          test_drivers,         test_idle_current,
        test_cancel,      test_too_much,       test_pins_rise,
        test_lost_messages, test_press_closes, test_press_sensor_blinks,
        test_feed_motor_rests, test_home_from_the_far_end,
        test_shared_sensor, test_wheel_slips, test_late_press_sensor};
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
