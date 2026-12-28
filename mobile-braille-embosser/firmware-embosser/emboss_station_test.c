#include "emboss_sim.h"
#include "emboss_station.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Both boards at once, on the pretend machine in emboss_sim: the ESP32-S3's
 * program, the wires, and the motor board's program. The Stop button, the relay,
 * and Go's two poles are pretend too, so a test only presses and lets go.
 */

#define SOUNDS 400

typedef struct desk {
    sim s;
    emboss_station station;
    int stop_down;
    int hood_up;
    int relay_sticks; /* the relay pulls in again without Go */
    int relay;
    int down[EMBOSS_BUTTONS];
    int go_at_press; /* Go goes down in the middle of a line, at this press */
    uint64_t tick_at;
    uint8_t back[256];
    size_t back_in;
    size_t back_out;
    int cut_back;
    const char *file;
    int sounding;
    struct {
        uint64_t on;
        uint64_t off;
    } sound[SOUNDS];
    int sounds;
    uint64_t first_move; /* the first pulse since this was last cleared */
    int64_t steps_were;
} desk;

static desk d;

static uint64_t ms(void)
{
    return d.s.now / (1000u * TICK);
}

static uint64_t desk_now(void *user)
{
    (void)user;
    return ms();
}

static int desk_button(void *user, emboss_button which)
{
    (void)user;
    return d.down[which];
}

static void desk_signal(void *user, int on)
{
    (void)user;
    if (on && !d.sounding && d.sounds < SOUNDS) {
        d.sound[d.sounds].on = ms();
        d.sound[d.sounds++].off = 0;
    }
    if (!on && d.sounding && d.sounds > 0) {
        d.sound[d.sounds - 1].off = ms();
    }
    d.sounding = on;
}

static size_t desk_link_read(void *user, uint8_t *data, size_t len)
{
    size_t n = 0;

    (void)user;
    while (n < len && d.back_out < d.back_in) {
        data[n++] = d.back[d.back_out++ % sizeof d.back];
    }
    return n;
}

static void desk_link_write(void *user, const uint8_t *data, size_t len)
{
    (void)user;
    to_spider(&d.s, data, len);
}

static size_t desk_file_read(void *user, uint32_t at, uint8_t *data, size_t len)
{
    (void)user;
    memcpy(data, d.file + at, len);
    return len;
}

static void desk_network(void *user, char *name, size_t name_len, char *address, size_t address_len)
{
    (void)user;
    (void)snprintf(name, name_len, "Room-12b");
    (void)snprintf(address, address_len, "10.0.4.27");
}

static void answer_from_spider(sim *s, const uint8_t *data, size_t len)
{
    size_t i;

    for (i = 0; i < len && !s->link_cut && !d.cut_back; i++) {
        d.back[d.back_in++ % sizeof d.back] = data[i];
    }
}

static int64_t all_steps(void)
{
    return d.s.steps[3] + d.s.steps[4] + d.s.steps[5] + d.s.steps[6] + d.s.steps[7];
}

static void desk_tick(sim *s)
{
    if (d.first_move == 0 && all_steps() != d.steps_were) {
        d.first_move = ms();
    }
    if (s->now < d.tick_at) {
        return;
    }
    d.tick_at = s->now + 5000u * TICK;
    if (d.go_at_press != 0 && s->presses >= d.go_at_press) {
        d.go_at_press = 0;
        d.down[EMBOSS_BUTTON_GO] = 1;
    }
    /* The relay: Stop breaks it, Go makes it, and then it holds itself. */
    d.relay = !d.stop_down && !d.hood_up && (d.relay || d.relay_sticks || d.down[EMBOSS_BUTTON_GO]);
    if ((s->mv > 0) != d.relay) {
        set_power(s, d.relay ? 24000 : 0);
    }
    emboss_station_run(&d.station);
}

static void wait_ms(uint64_t time)
{
    run_us(&d.s, time * 1000u);
}

static void tap(emboss_button which)
{
    d.down[which] = 1;
    wait_ms(120);
    d.down[which] = 0;
    wait_ms(60);
}

static void hold(emboss_button which)
{
    d.down[which] = 1;
    wait_ms(2200);
    d.down[which] = 0;
    wait_ms(60);
}

static void watch(void)
{
    d.sounds = 0;
    d.steps_were = all_steps();
    d.first_move = 0;
}

/* The sounds since watch(), as S for short and L for long. */
static const char *heard(void)
{
    static char said[SOUNDS + 1];
    int i;

    for (i = 0; i < d.sounds; i++) {
        uint64_t off = d.sound[i].off == 0 ? ms() : d.sound[i].off;

        said[i] = off - d.sound[i].on >= 500 ? 'L' : 'S';
    }
    said[i] = '\0';
    return said;
}

static void expect_heard(const char *want, const char *message)
{
    if (strcmp(heard(), want) != 0) {
        fprintf(stderr, "  heard %s, not %s\n", heard(), want);
    }
    expect(strcmp(heard(), want) == 0, message);
}

/* The first sound is one long pulse, and nothing moves until it has ended. */
static void expect_warning(const char *message)
{
    int ok = d.sounds > 0 && d.sound[0].off != 0 && d.sound[0].off - d.sound[0].on >= 1000 &&
             d.first_move > d.sound[0].off;

    if (!ok) {
        fprintf(stderr, "  sound %d to %d, first move %d\n", (int)d.sound[0].on,
                (int)d.sound[0].off, (int)d.first_move);
    }
    expect(ok, message);
}

static void switch_on(void)
{
    emboss_station_hal hal = {NULL,           desk_now,        desk_button,    desk_signal,
                              desk_link_read, desk_link_write, desk_file_read, desk_network};

    memset(&d, 0, sizeof d);
    start(&d.s, emboss_machine_design);
    d.s.mv = 0;
    d.s.tick = desk_tick;
    d.s.answer = answer_from_spider;
    d.s.now = 5000u * TICK;
    emboss_station_init(&d.station, &hal);
#if EMBOSSER_VERSION >= 3
    d.station.test = EMBOSS_TEST_PASSED; /* test_daily has the real thing */
#endif
}

static void make_ready(void)
{
    switch_on();
    wait_ms(1000);
    tap(EMBOSS_BUTTON_GO);
    wait_ms(2500);
    expect(!d.station.radio.faulted, "Go makes the machine ready");
}

static void give(const char *text)
{
    expect(emboss_station_receive(&d.station), "a file is taken when nothing is going on");
    wait_ms(50);
    d.file = text;
    expect(emboss_station_received(&d.station, (uint32_t)strlen(text)), "and handed over");
}

static braillatron_job_state state(void)
{
    braillatron_fault_reason fault;

    return emboss_station_state(&d.station, &fault);
}

/* Until the job ends, the machine stops, or time runs out. */
static void finish(uint64_t limit_ms)
{
    uint64_t end = ms() + limit_ms;

    while (ms() < end && state() != BRAILLATRON_JOB_DONE && state() != BRAILLATRON_JOB_FAULT) {
        wait_ms(20);
    }
}

/* Press Go after a stop, and wait for the job to end. */
static void go_on(void)
{
    watch();
    tap(EMBOSS_BUTTON_GO);
    wait_ms(700);
    finish(60000);
    wait_ms(1500);
}

/* The pulses at 5 and 10 seconds after the machine stopped. */
static void hear_repeats(void)
{
    wait_ms(1600);
    watch();
    wait_ms(10600);
}

static const char line_text[] = "! /UD5T R1D ! PAGE AL\\D & ?5 WROT";

static void test_first_page(void)
{
    static const char two_pages[] = "ABC DEF\n! /UD5T R1D\fSECOND PAGE\n";

    switch_on();
    watch();
    wait_ms(11900);
    expect_heard("SSS", "when it is switched on it says 'stopped' every 5 seconds");
    expect(d.first_move == 0, "and nothing moves");
    expect(strstr(emboss_station_words(&d.station), "Stopped") != NULL, "in words too");

    watch();
    tap(EMBOSS_BUTTON_GO);
    wait_ms(6000);
    expect_heard("SL", "Go with nothing to print says that all is well");
    expect(d.first_move == 0, "and moves nothing");

    watch();
    give(two_pages);
    expect(!emboss_station_receive(&d.station), "a second file has to wait");
    wait_ms(100);
    expect(state() == BRAILLATRON_JOB_QUEUED, "the job waits for its warning");
    wait_ms(2000);
    expect(state() == BRAILLATRON_JOB_PRINTING, "then prints");
    finish(60000);
    wait_ms(1500);
    expect_warning("a job gives its warning before anything moves");
    expect_heard("LSSSSSS", "one long pulse, and three short ones for each page");
    expect_page(&d.s, 0, "ABC DEF\n! /UD5T R1D", "the first page is right");
    expect_page(&d.s, 1, "SECOND PAGE", "and the second");
    expect(d.s.bad_dots == 0, "every dot is in its place");
    expect(state() == BRAILLATRON_JOB_DONE, "the file is done");

    d.s.moved_in_paper = 0;
    watch();
    tap(EMBOSS_BUTTON_PAPER);
    wait_ms(6000);
    expect_warning("Paper warns before it moves");
    expect_heard("LSSS", "and says when the page is out");
    expect(d.s.at[EMBOSS_STEPS_SOCKET_Y] == (EMBOSSER_VERSION == 2 ? 84480 : 21120),
           "it stops at the top of the next page");
}

static void test_file_before_go(void)
{
    switch_on();
    wait_ms(3000);
    give("WAITING FOR GO\n");
    watch();
    wait_ms(9000);
    expect(d.first_move == 0, "a file that arrives early does not start the machine");
    go_on();
    expect_warning("Go, then the warning, then the file");
    expect_heard("LSSS", "with one warning, not two");
    expect_page(&d.s, 0, "WAITING FOR GO", "and it prints");
}

static void test_stop(uint64_t after_ms)
{
    char text[3 * 34 + 1];

    (void)snprintf(text, sizeof text, "%s\n%s\n%s", line_text, line_text, line_text);
    make_ready();
    give(text);
    wait_ms(after_ms);
    d.stop_down = 1;
    wait_ms(300);
    expect(state() == BRAILLATRON_JOB_FAULT, "Stop stops it");
    watch();
    tap(EMBOSS_BUTTON_GO);
    tap(EMBOSS_BUTTON_INFO);
    wait_ms(3000);
    expect(strspn(heard(), "S") == (size_t)d.sounds, "while Stop is down, every answer is 'stopped'");
    d.stop_down = 0;
    wait_ms(7000);
    expect(d.first_move == 0, "releasing Stop moves nothing");
    go_on();
    expect(state() == BRAILLATRON_JOB_DONE, "Go finishes the job");
    expect_warning("Go warns before anything moves");
    expect_heard("LSSS", "with one long pulse, then 'page finished'");
    if (!d.s.feeding_at_stop) {
        expect_page(&d.s, d.s.at[EMBOSS_STEPS_SOCKET_Y] > SECOND_PAGE ? 1 : 0, text,
                    "the whole page is printed again");
    }
    expect_safe(&d.s, "Stop");
}

static void test_stops(void)
{
    static const uint64_t moments[] = {200, 900, 1500, 2600, 4000, 6500, 9100, 12000};
    size_t i;

    for (i = 0; i < sizeof moments / sizeof moments[0]; i++) {
        test_stop(moments[i]);
    }
}

/* Go held down while Stop is released: the relay pulls in, but that is not a go-ahead. */
static void test_go_held(void)
{
    emboss_station_hal hal;

    make_ready();
    give(line_text);
    wait_ms(5000);
    d.stop_down = 1;
    wait_ms(1000);
    d.down[EMBOSS_BUTTON_GO] = 1;
    wait_ms(700);
    d.stop_down = 0;
    wait_ms(600);
    expect(d.s.mv > 0, "the relay pulls in by itself");
    watch();
    d.down[EMBOSS_BUTTON_GO] = 0;
    wait_ms(4000);
    expect(d.first_move == 0 && state() == BRAILLATRON_JOB_FAULT, "but nothing moves");
    expect(strchr(heard(), 'L') == NULL, "and it still says 'stopped'");
    go_on();
    expect(state() == BRAILLATRON_JOB_DONE, "a new press of Go works");
    expect_warning("with its warning");

    /* Already held before Stop was pressed. */
    make_ready();
    give(line_text);
    wait_ms(5000);
    d.down[EMBOSS_BUTTON_GO] = 1;
    wait_ms(500);
    d.stop_down = 1;
    wait_ms(300);
    d.stop_down = 0;
    wait_ms(500);
    watch();
    d.down[EMBOSS_BUTTON_GO] = 0;
    wait_ms(4000);
    expect(d.first_move == 0, "Go held from before the stop does not count either");

    /* The machine jams while Go is down. The relay stays in, so only the order counts. */
    make_ready();
    d.s.slip_socket = EMBOSS_STEPS_SOCKET_X;
    d.s.slip_at_press = 9;
    d.go_at_press = 31;
    give(line_text);
    while (state() != BRAILLATRON_JOB_FAULT && ms() < 60000) {
        wait_ms(5);
    }
    expect(d.station.button[EMBOSS_BUTTON_GO].down && !d.station.button[EMBOSS_BUTTON_GO].held,
           "Go is down, and it is still a short press");
    watch();
    d.down[EMBOSS_BUTTON_GO] = 0;
    wait_ms(4000);
    expect(d.first_move == 0 && state() == BRAILLATRON_JOB_FAULT, "nor Go held from before a jam");

    /* Held at switch-on, as if the switch were stuck. */
    switch_on();
    d.down[EMBOSS_BUTTON_GO] = 1;
    hal = d.station.hal;
    emboss_station_init(&d.station, &hal);
    wait_ms(6000);
    watch();
    d.down[EMBOSS_BUTTON_GO] = 0;
    wait_ms(4000);
    expect(d.first_move == 0 && state() == BRAILLATRON_JOB_FAULT, "nor Go held at switch-on");
}

static void test_cancel(void)
{
    static const char next[] = "NEXT ONE";
    int presses;
    int way;

    /* While it prints; the second time, the cancel message is lost once. */
    for (way = 0; way < 2; way++) {
        make_ready();
        give(line_text);
        wait_ms(4200);
        watch();
        d.down[EMBOSS_BUTTON_GO] = 1;
        d.s.spoil_op = way == 0 ? 0 : EMBOSS_LINK_OP_CANCEL;
        wait_ms(3400);
        expect(d.s.spoil_op == 0, "a cancel was sent");
        d.down[EMBOSS_BUTTON_GO] = 0;
        wait_ms(500);
        presses = d.s.presses;
        wait_ms(4000);
        expect(presses == d.s.presses && presses < 34, "holding Go stops the job");
        expect_heard("SL", "and answers");
        expect(state() == BRAILLATRON_JOB_IDLE, "it is ready for another");
        give(next);
        finish(40000);
        expect_page(&d.s, 1, next, "the next file starts on a fresh sheet");
    }

    /* After Stop, with the power back by that same press. */
    make_ready();
    give(line_text);
    wait_ms(5000);
    d.stop_down = 1;
    wait_ms(500);
    d.stop_down = 0;
    wait_ms(500);
    hold(EMBOSS_BUTTON_GO);
    wait_ms(1500);
    expect(state() == BRAILLATRON_JOB_IDLE, "holding Go after Stop drops the job");
    watch();
    wait_ms(5000);
    expect(d.first_move == 0, "and moves nothing");
    give(next);
    finish(40000);
    expect_page(&d.s, 1, next, "and the next file starts on a fresh sheet");

    /* With Stop still down, the job goes but the machine stays stopped. */
    make_ready();
    give(line_text);
    wait_ms(5000);
    d.stop_down = 1;
    wait_ms(500);
    hold(EMBOSS_BUTTON_GO);
    expect(state() == BRAILLATRON_JOB_FAULT, "Stop still wins");
    d.stop_down = 0;
    wait_ms(500);
    tap(EMBOSS_BUTTON_GO);
    wait_ms(3000);
    expect(state() == BRAILLATRON_JOB_IDLE, "the job does not come back");

    /* A file that is still arriving. */
    expect(emboss_station_receive(&d.station), "a file starts to arrive");
    hold(EMBOSS_BUTTON_GO);
    expect(!emboss_station_received(&d.station, 5), "a cancelled file is not printed");
    wait_ms(1000);
    expect(state() == BRAILLATRON_JOB_IDLE, "and it is ready again");
}

static void test_paper_out(void)
{
    make_ready();
    d.s.input_stuck[EMBOSS_INPUT_PAPER] = 1;
    wait_ms(500);
    give(line_text);
    finish(20000);
    d.s.spoil_op = EMBOSS_LINK_OP_CLEAR_FAULT; /* for the Go further down */
    hear_repeats();
    expect_heard("SSSS", "no paper is two short pulses every 5 seconds");
    expect(strstr(emboss_station_words(&d.station), "Out of paper") != NULL, "in words too");
    watch();
    hold(EMBOSS_BUTTON_INFO);
    wait_ms(1500);
    expect(d.first_move == 0 && d.station.job == EMBOSS_JOB_FILE,
           "holding Info does not try to print without paper");
    d.s.input_stuck[EMBOSS_INPUT_PAPER] = 0;
    wait_ms(500);
    go_on();
    expect(state() == BRAILLATRON_JOB_DONE, "with new paper, Go prints it");
    expect_warning("after its warning");
}

static void test_jam(void)
{
    make_ready();
    d.s.slip_socket = EMBOSS_STEPS_SOCKET_X;
    d.s.slip_at_press = 9;
    give(line_text);
    finish(30000);
    hear_repeats();
    expect_heard("LLLL", "a fault is two long pulses every 5 seconds");
    go_on();
    expect(state() == BRAILLATRON_JOB_DONE, "Go works with the relay already in");
    expect_page(&d.s, 1, line_text, "and prints the page again");
}

static void test_status_page(void)
{
    static char want[400];
    char braille[64];

    make_ready();
    watch();
    tap(EMBOSS_BUTTON_INFO);
    wait_ms(1500);
    expect_heard("SL", "Info says that all is well");
    watch();
    hold(EMBOSS_BUTTON_INFO);
    finish(60000);
    wait_ms(1500);
    expect_warning("the status page gives its warning");
    expect_heard("LSSS", "and nothing else");
    (void)snprintf(want, sizeof want,
                   ",BRAILLATRON EMBOSSER\n,VERSION #J4A\n,MOTOR BOARD CONNECTED\n"
                   ",NETWORK ,ROOM-#AB;B\n,ADDRESS #AJ4J4D4BG\n,PAPER LOADED\n,NO FAULTS\n"
                   "=================================");
    expect_page(&d.s, 0, want, "the status page is right");
    (void)emboss_braille(braille, sizeof braille, "a_b/c 3x 4a 50%!");
    expect(strcmp(braille, "A.-B_/C #CX #D;A #EJ86") == 0, "symbols are right");
    expect(emboss_braille(braille, 6, "ABCDEF") < 6, "a long name does not overrun");
}

static void test_link(void)
{
    int64_t steps;

    /* Unplugged. */
    make_ready();
    give(line_text);
    wait_ms(4000);
    d.s.link_cut = 1;
    wait_ms(3000);
    steps = all_steps();
    watch();
    wait_ms(9000);
    expect(steps == all_steps(), "with the link unplugged, the motors stop");
    expect(strncmp(heard(), "LL", 2) == 0, "and it reports a fault");
    expect(strstr(emboss_station_words(&d.station), "not answering") != NULL, "and why");
    d.s.link_cut = 0;
    wait_ms(2000);
    expect(state() == BRAILLATRON_JOB_FAULT, "plugging it in starts nothing");
    go_on();
    expect(state() == BRAILLATRON_JOB_DONE, "Go does");

    /* Only the wire back to the ESP32-S3 is broken. */
    make_ready();
    give(line_text);
    wait_ms(2600);
    d.cut_back = 1;
    wait_ms(4000);
    steps = all_steps();
    wait_ms(5000);
    expect(steps == all_steps() && !d.s.enabled, "if it cannot hear the Spider, the motors stop");
}

/* One damaged message at each point of a short job, both ways. */
static void test_noise(void)
{
    int way;
    int i;

    for (way = 0; way < 2; way++) {
        for (i = 1; i <= 24; i++) {
            make_ready();
            give("NOISE");
            if (way == 0) {
                d.s.spoil_to = i;
            } else {
                d.s.spoil_from = i;
            }
            finish(30000);
            if (state() == BRAILLATRON_JOB_FAULT) {
                go_on();
            }
            expect(state() == BRAILLATRON_JOB_DONE, "a damaged message never hangs a job");
            expect_page(&d.s, d.s.at[EMBOSS_STEPS_SOCKET_Y] > SECOND_PAGE ? 1 : 0, "NOISE",
                        "and never costs a cell");
        }
    }
}

#if EMBOSSER_VERSION >= 3
static void new_day(void)
{
    switch_on();
    d.station.test = EMBOSS_TEST_HOOD;
    wait_ms(1000);
    give("GOOD MORNING");
}

static void go_and_listen(const char *want, const char *message)
{
    watch();
    tap(EMBOSS_BUTTON_GO);
    wait_ms(4000);
    expect_heard(want, message);
    expect(d.first_move == 0, "and nothing moves");
}

/* The hood, then Stop. Nothing may move until both have cut the motors' power. */
static void test_daily(void)
{
    int i;

    new_day();
    expect(strstr(emboss_station_words(&d.station), "Stopped") != NULL, "first it is stopped");
    go_and_listen("LS", "Go asks for the hood");
    expect(strstr(emboss_station_words(&d.station), "Lift the hood") != NULL, "in words too");
    for (i = 0; i < 2; i++) { /* pressing the buttons is no way round it */
        watch();
        tap(EMBOSS_BUTTON_PAPER);
        wait_ms(1500);
        hold(EMBOSS_BUTTON_INFO);
        wait_ms(1500);
        tap(EMBOSS_BUTTON_GO);
        wait_ms(20000);
        expect(d.first_move == 0, "no button moves anything before the test");
    }
    d.hood_up = 1;
    wait_ms(1000);
    d.hood_up = 0;
    wait_ms(3000);
    expect(d.s.mv == 0 && state() == BRAILLATRON_JOB_FAULT, "shutting the hood starts nothing");
    go_and_listen("LSS", "the next Go asks for Stop");
    expect(strstr(emboss_station_words(&d.station), "Press Stop") != NULL, "in words too");
    d.stop_down = 1;
    wait_ms(1000);
    d.stop_down = 0;
    wait_ms(3000);
    expect(d.first_move == 0, "still nothing has moved");
    go_on();
    expect_warning("after the test, Go gives the usual warning");
    expect(state() == BRAILLATRON_JOB_DONE, "and the waiting file prints");
    expect_page(&d.s, 0, "GOOD MORNING", "correctly");

    /* Later stops the same day are ordinary ones. */
    d.stop_down = 1;
    wait_ms(1000);
    d.stop_down = 0;
    give("AGAIN");
    go_on();
    expect(state() == BRAILLATRON_JOB_DONE, "a later stop does not ask again");

    /* A slow hand: Go is still down when the hood shuts, which the relay allows. */
    new_day();
    tap(EMBOSS_BUTTON_GO);
    wait_ms(3000);
    d.hood_up = 1;
    wait_ms(1000);
    d.down[EMBOSS_BUTTON_GO] = 1;
    wait_ms(300);
    d.hood_up = 0;
    wait_ms(300);
    d.down[EMBOSS_BUTTON_GO] = 0;
    wait_ms(1000);
    expect(d.station.test == EMBOSS_TEST_STOP, "holding Go is not a failed test");

    /* The relay lets the power back by itself. */
    for (i = 0; i < 2; i++) {
        new_day();
        tap(EMBOSS_BUTTON_GO);
        wait_ms(3000);
        if (i == 1) {
            d.hood_up = 1;
            wait_ms(1000);
            d.hood_up = 0;
            wait_ms(1000);
            tap(EMBOSS_BUTTON_GO);
            wait_ms(3000);
        }
        d.stop_down = 1;
        wait_ms(1000);
        d.relay_sticks = 1;
        d.stop_down = 0;
        wait_ms(3000);
        expect(d.station.test == EMBOSS_TEST_FAILED, "power that comes back before Go is caught");
        expect(strstr(emboss_station_words(&d.station), "Do not use") != NULL, "in plain words");
        hear_repeats();
        expect(strncmp(heard(), "LLLL", 4) == 0, "and as a fault");
        watch();
        tap(EMBOSS_BUTTON_GO);
        wait_ms(20000);
        tap(EMBOSS_BUTTON_PAPER);
        wait_ms(3000);
        expect(d.first_move == 0, "and Go does not get past it");
    }
}
#else
static void test_daily(void)
{
}
#endif

int main(int argc, char **argv)
{
    static void (*const tests[])(void) = {test_first_page, test_file_before_go, test_stops,
                                          test_go_held,    test_cancel,         test_paper_out,
                                          test_jam,        test_status_page,    test_link,
                                          test_noise,      test_daily};
    int only = argc > 1 ? atoi(argv[1]) : -1;
    int i;

    for (i = 0; i < (int)(sizeof tests / sizeof tests[0]); i++) {
        if (only < 0 || only == i) {
            tests[i]();
        }
    }
    if (failures != 0) {
        fprintf(stderr, "emboss_station_test: %d failed\n", failures);
        return 1;
    }
    printf("emboss_station_test: ok\n");
    return 0;
}
