#include "emboss_pipeline.h"
#include "emboss_radio.h"
#include "emboss_spider.h"

#include <stdio.h>
#include <string.h>

#define MAX_PRESSES 4000
#define WIRE_CAP 20000

typedef struct wire {
    uint8_t bytes[WIRE_CAP];
    size_t len;
} wire;

typedef struct press_evt {
    uint8_t left;
    uint8_t right;
    int32_t x_um;
    int64_t y_um;
} press_evt;

/* Both boards, the wires between them, and what the motors were told. */
typedef struct bench {
    emboss_pipeline pipeline;
    emboss_spider spider;
    emboss_radio radio;
    embosser_link_parser back_parser;
    wire forward;
    wire back;
    char status[64];
    press_evt presses[MAX_PRESSES];
    size_t count;
    int64_t y_um;
    int homes;
    int enabled;
    size_t stop_at; /* lose motor power during this press, counting from 1 */
    uint64_t now_ms;
} bench;

static int failures = 0;

static void fail(const char *message)
{
    fprintf(stderr, "FAIL: %s\n", message);
    failures++;
}

static void expect_true(int condition, const char *message)
{
    if (!condition) {
        fail(message);
    }
}

static void on_press(void *user, uint8_t left, uint8_t right, int32_t x_um)
{
    bench *b = user;

    if (b->count >= MAX_PRESSES) {
        fail("press recorder overflow");
        return;
    }
    b->presses[b->count].left = left;
    b->presses[b->count].right = right;
    b->presses[b->count].x_um = x_um;
    b->presses[b->count].y_um = b->y_um;
    b->count++;
    if (b->count == b->stop_at) {
        emboss_spider_set_motor_power(&b->spider, 0);
    }
}

static void on_feed_y(void *user, int32_t delta_um)
{
    bench *b = user;

    b->y_um += delta_um;
}

static void on_enable(void *user, int enabled)
{
    bench *b = user;

    b->enabled = enabled;
}

static int on_home(void *user)
{
    bench *b = user;

    b->homes++;
    return 1;
}

static void on_tx(void *user, const uint8_t *frame, size_t len)
{
    wire *out = user;

    if (out->len + len > WIRE_CAP) {
        fail("wire overflow");
        return;
    }
    memcpy(out->bytes + out->len, frame, len);
    out->len += len;
}

static void setup(bench *b)
{
    emboss_motor motor;

    memset(b, 0, sizeof *b);
    b->enabled = -1;
    memset(&motor, 0, sizeof motor);
    motor.user = b;
    motor.press = on_press;
    motor.feed_y = on_feed_y;
    motor.set_enable = on_enable;
    motor.home = on_home;
    emboss_pipeline_init(&b->pipeline, &motor, b->status, sizeof b->status);
    emboss_radio_init(&b->radio, on_tx, &b->forward);
    emboss_spider_init(&b->spider, &b->pipeline, on_tx, &b->back);
    embosser_link_parser_init(&b->back_parser);
}

/* Carry frames both ways until the wires are quiet. */
static void pump(bench *b)
{
    static uint8_t copy[WIRE_CAP];

    while (b->forward.len > 0 || b->back.len > 0) {
        size_t n = b->forward.len;
        size_t i;

        memcpy(copy, b->forward.bytes, n);
        b->forward.len = 0;
        emboss_spider_rx(&b->spider, copy, n, b->now_ms);

        n = b->back.len;
        memcpy(copy, b->back.bytes, n);
        b->back.len = 0;
        for (i = 0; i < n; i++) {
            uint8_t opcode = 0;
            uint8_t payload[EMBOSS_LINK_MAX_PAYLOAD];
            uint8_t len = 0;

            if (!embosser_link_parser_feed(&b->back_parser, copy[i], &opcode, payload, &len)) {
                continue;
            }
            if (opcode != EMBOSS_LINK_OP_STATUS || len != 2) {
                fail("spider sent a frame that is not a status");
                continue;
            }
            emboss_radio_on_status(&b->radio, (braillatron_job_state)payload[0],
                                   (braillatron_fault_reason)payload[1]);
        }
    }
}

static void beat(bench *b)
{
    b->now_ms += 100;
    emboss_radio_heartbeat(&b->radio);
    pump(b);
}

/* Offer the text the way the USB task will: keep what was not taken. */
static size_t send_text(bench *b, const char *text)
{
    size_t len = strlen(text);
    size_t at = 0;

    while (at < len) {
        size_t took = emboss_radio_feed(&b->radio, (const uint8_t *)text + at, len - at);

        at += took;
        pump(b);
        if (took == 0 && (b->radio.faulted || !b->radio.beating)) {
            break;
        }
    }
    return at;
}

static int feed_parser(embosser_link_parser *parser, const uint8_t *frame, size_t len,
                       uint8_t *opcode, uint8_t *payload, uint8_t *payload_len)
{
    size_t i;
    int got = 0;

    for (i = 0; i < len; i++) {
        if (embosser_link_parser_feed(parser, frame[i], opcode, payload, payload_len)) {
            got = 1;
        }
    }
    return got;
}

static void test_roundtrip(void)
{
    embosser_link_parser parser;
    uint8_t frame[16];
    uint8_t opcode = 0;
    uint8_t payload[EMBOSS_LINK_MAX_PAYLOAD];
    uint8_t payload_len = 0;
    uint8_t cell = 0x15;
    size_t n;
    uint8_t good[16];
    size_t good_len;

    embosser_link_parser_init(&parser);
    n = embosser_link_encode(frame, sizeof frame, EMBOSS_LINK_OP_CELL, &cell, 1);
    expect_true(n == 6, "cell frame is sync opcode len mask crc16");
    expect_true(feed_parser(&parser, frame, n, &opcode, payload, &payload_len),
                "a good cell frame parses");
    expect_true(opcode == EMBOSS_LINK_OP_CELL && payload_len == 1 && payload[0] == 0x15,
                "cell payload survives the round trip");

    frame[n - 1] ^= 0x01;
    embosser_link_parser_init(&parser);
    expect_true(!feed_parser(&parser, frame, n, &opcode, payload, &payload_len),
                "a flipped CRC byte is dropped");

    good_len = embosser_link_encode(good, sizeof good, EMBOSS_LINK_OP_HEARTBEAT, NULL, 0);
    expect_true(good_len == 5, "heartbeat frame is five bytes");
    expect_true(feed_parser(&parser, good, good_len, &opcode, payload, &payload_len),
                "the next good frame still parses after a bad CRC");
    expect_true(opcode == EMBOSS_LINK_OP_HEARTBEAT && payload_len == 0,
                "the recovered frame is a heartbeat");
}

static void test_nothing_moves_before_heartbeat(void)
{
    static bench b;

    setup(&b);
    expect_true(b.enabled == 0, "spider init leaves motors off");
    expect_true(send_text(&b, "= =") == 0, "the ESP32 holds the file until it has sent a heartbeat");
    {
        const uint8_t cell = 0x3F;
        uint8_t frame[16];
        size_t n = embosser_link_encode(frame, sizeof frame, EMBOSS_LINK_OP_CELL, &cell, 1);

        emboss_spider_rx(&b.spider, frame, n, 0);
    }
    expect_true(b.count == 0 && b.homes == 0, "a cell before the heartbeat moves nothing");
    expect_true(emboss_pipeline_motors_enabled(&b.pipeline) == 0, "motors stay disabled");
}

static void test_heartbeat_gap_cuts_power(void)
{
    static bench b;
    size_t before;

    setup(&b);
    beat(&b);
    expect_true(b.enabled == 1, "heartbeat enables motors");
    send_text(&b, "= ");
    before = b.count;
    emboss_spider_poll(&b.spider, b.now_ms + EMBOSS_LINK_HEARTBEAT_MS - 1u);
    expect_true(b.enabled == 1, "a gap under 1000 ms stays armed");
    emboss_spider_poll(&b.spider, b.now_ms + EMBOSS_LINK_HEARTBEAT_MS);
    expect_true(b.enabled == 0, "1000 ms is a safety cut");
    expect_true(strcmp(b.status, "BRFSTAT fault safety\n") == 0, "the cut publishes safety");
    beat(&b);
    expect_true(b.count == before && b.enabled == 0, "a later heartbeat does not restart it");
}

static void test_one_page_at_a_time(void)
{
    static bench b;
    const char *text = "A\n\fB\n\fC\n";
    size_t took;

    setup(&b);
    beat(&b);
    took = emboss_radio_feed(&b.radio, (const uint8_t *)text, strlen(text));
    expect_true(took == 3, "the ESP32 stops at the end of a page");
    expect_true(emboss_radio_feed(&b.radio, (const uint8_t *)text + took, 1) == 0,
                "and takes no more until that page is embossed");
    pump(&b);
    expect_true(emboss_radio_feed(&b.radio, (const uint8_t *)text + took, 1) == 1,
                "done lets the next page start");
}

static void test_long_file(void)
{
    static bench b;
    int line;

    /* 60 lines with no form feeds are three sheets. */
    setup(&b);
    beat(&b);
    for (line = 0; line < 60; line++) {
        send_text(&b, "= =\n");
    }
    emboss_radio_finish(&b.radio);
    pump(&b);
    expect_true(b.y_um == 3 * (int64_t)EMBOSSER_PAGE_LENGTH_UM, "60 lines are three sheets");
    expect_true(emboss_pipeline_state(&b.pipeline) == BRAILLATRON_JOB_DONE, "the job is done");
    /* Each line needs stops at 0, 2, 4 and 6 cells. */
    expect_true(b.count == 60 * 4, "no cell was lost or repeated at a page break");
}

/* Stop at every possible press, then check the reprinted page is complete. */
static void test_stop_anywhere(void)
{
    static bench clean;
    static bench b;
    const char *text = "ABC DEF\n=====\nQ R\n\fNEXT\n\f";
    size_t page_one = 0;
    size_t stop;
    size_t i;

    setup(&clean);
    beat(&clean);
    send_text(&clean, text);
    while (page_one < clean.count && clean.presses[page_one].y_um < EMBOSSER_PAGE_LENGTH_UM) {
        page_one++;
    }
    for (stop = 1; stop <= page_one; stop++) {
        size_t at;

        setup(&b);
        emboss_spider_set_motor_power(&b.spider, 1);
        beat(&b);
        b.stop_at = stop;
        at = send_text(&b, text);
        expect_true(b.count == stop, "nothing is pressed after the stop");
        expect_true(b.radio.faulted, "the ESP32 knows");

        emboss_radio_resume(&b.radio);
        pump(&b);
        beat(&b);
        expect_true(b.count == stop && b.radio.faulted, "Go is refused while Stop is still in");

        emboss_spider_set_motor_power(&b.spider, 1);
        beat(&b);
        beat(&b);
        expect_true(b.count == stop, "power coming back moves nothing");

        emboss_radio_resume(&b.radio);
        pump(&b);
        beat(&b);
        send_text(&b, text + at);
        expect_true(b.homes == 2, "it finds zero again");
        expect_true(b.count == stop + clean.count, "both pages are embossed in full");
        for (i = 0; i < clean.count && stop + i < b.count; i++) {
            const press_evt *want = &clean.presses[i];
            const press_evt *got = &b.presses[stop + i];

            if (got->left != want->left || got->right != want->right || got->x_um != want->x_um ||
                got->y_um != want->y_um + EMBOSSER_PAGE_LENGTH_UM) {
                fail("the reprint differs from a clean print one sheet later");
                break;
            }
        }
    }
}

static void test_stop_near_the_end_of_a_file(void)
{
    static bench b;

    /* No form feed, and Stop lands on the last press, after finish was asked. */
    setup(&b);
    beat(&b);
    send_text(&b, "=");
    b.stop_at = 2;
    emboss_radio_finish(&b.radio);
    pump(&b);
    expect_true(b.radio.faulted, "stopped on the last press");
    emboss_spider_set_motor_power(&b.spider, 1);
    emboss_radio_resume(&b.radio);
    pump(&b);
    beat(&b);
    expect_true(b.count == 4, "the cell is made again, both halves");
    expect_true(emboss_pipeline_state(&b.pipeline) == BRAILLATRON_JOB_DONE, "and the job ends");
    expect_true(b.y_um == 2 * (int64_t)EMBOSSER_PAGE_LENGTH_UM, "spoiled sheet and good sheet");
}

static void test_cancel_and_paper(void)
{
    static bench b;

    setup(&b);
    beat(&b);
    send_text(&b, "= = \n");
    expect_true(emboss_radio_paper(&b.radio) == 0, "Paper is ignored during a job");
    emboss_radio_cancel(&b.radio);
    pump(&b);
    expect_true(emboss_radio_paper(&b.radio) == 1, "after a cancel it ejects");
    pump(&b);
    expect_true(b.y_um == EMBOSSER_PAGE_LENGTH_UM, "to the next page top");
    expect_true(emboss_radio_paper(&b.radio) == 1, "and again");
    pump(&b);
    expect_true(b.y_um == 2 * (int64_t)EMBOSSER_PAGE_LENGTH_UM, "one blank sheet");
}

static void test_cancel_after_stop(void)
{
    static bench b;
    size_t before;

    setup(&b);
    beat(&b);
    b.stop_at = 2;
    send_text(&b, "==== ====\n");
    before = b.count;
    emboss_spider_set_motor_power(&b.spider, 1);
    emboss_radio_cancel(&b.radio);
    pump(&b);
    beat(&b);
    beat(&b);
    expect_true(b.count == before, "a cancelled page is not repeated");
    send_text(&b, "= \n\f");
    expect_true(b.presses[before].y_um == EMBOSSER_PAGE_LENGTH_UM,
                "the next job starts on a clean sheet");
}

int main(void)
{
    test_roundtrip();
    test_nothing_moves_before_heartbeat();
    test_heartbeat_gap_cuts_power();
    test_one_page_at_a_time();
    test_long_file();
    test_stop_anywhere();
    test_stop_near_the_end_of_a_file();
    test_cancel_and_paper();
    test_cancel_after_stop();
    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("emboss_link_test: ok\n");
    return 0;
}
