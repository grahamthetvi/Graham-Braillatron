#include "emboss_pipeline.h"

#include <stdio.h>
#include <string.h>

/*
 * The recorder is a sheet of paper. Every press drops dots where the two wheels
 * really are, and the tests read the finished sheet back as cells. A wrong
 * delay, order, or column mask shows up as the wrong letters.
 */
#define SHEET_LINES 200
#define SHEET_CELLS 40
#define WHEEL_FROM_CENTRE_UM (EMBOSSER_WHEEL_SPACING_UM / 2)
/* The right column of cell 0 is under wheel B when the carriage is at home. */
#define FIRST_RIGHT_COLUMN_UM WHEEL_FROM_CENTRE_UM

typedef struct sheet {
    uint8_t cells[SHEET_LINES][SHEET_CELLS];
    int64_t y_um;
    int32_t x_um;
    int32_t max_x_um;
    int presses;
    int homes;
    int home_ok;
    int enabled;
    int moves_before_home;
    int fault_on_press; /* cut power during this press, counting from 1 */
    emboss_pipeline *pipeline;
} sheet;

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

static void mark(sheet *s, int32_t x_um, uint8_t pattern)
{
    int32_t from_first = x_um - (FIRST_RIGHT_COLUMN_UM - EMBOSSER_COLUMN_PITCH_UM);
    int64_t line;
    int32_t cell;
    int32_t rest;

    if (pattern == 0) {
        return;
    }
    if (from_first < 0) {
        fail("a dot landed left of the first cell");
        return;
    }
    cell = from_first / BRAILLATRON_CELL_PITCH_UM;
    rest = from_first % BRAILLATRON_CELL_PITCH_UM;
    /* The sheet is indexed by 10 mm lines from each 279.4 mm page top. */
    line = (s->y_um / EMBOSSER_PAGE_LENGTH_UM) * EMBOSSER_PAGE_LINES +
           (s->y_um % EMBOSSER_PAGE_LENGTH_UM) / BRAILLATRON_LINE_ADVANCE_UM;
    if (line >= SHEET_LINES || cell >= SHEET_CELLS) {
        fail("a dot landed off the sheet");
        return;
    }
    if (rest == 0) {
        s->cells[line][cell] |= pattern;
    } else if (rest == EMBOSSER_COLUMN_PITCH_UM) {
        s->cells[line][cell] |= (uint8_t)(pattern << 3);
    } else {
        fail("a dot landed between columns");
    }
}

static void on_press(void *user, uint8_t left, uint8_t right, int32_t x_um)
{
    sheet *s = user;

    s->presses++;
    if (s->homes == 0) {
        s->moves_before_home = 1;
    }
    if (x_um != s->x_um) {
        fail("press was told a position the carriage is not at");
    }
    if (s->fault_on_press == s->presses) {
        emboss_pipeline_safety_cut(s->pipeline);
        return;
    }
    mark(s, s->x_um - WHEEL_FROM_CENTRE_UM, left);
    mark(s, s->x_um + WHEEL_FROM_CENTRE_UM, right);
}

static void on_travel_x(void *user, int32_t delta_um)
{
    sheet *s = user;

    if (s->homes == 0) {
        s->moves_before_home = 1;
    }
    s->x_um += delta_um;
    if (s->x_um > s->max_x_um) {
        s->max_x_um = s->x_um;
    }
}

static void on_feed_y(void *user, int32_t delta_um)
{
    sheet *s = user;

    if (s->homes == 0) {
        s->moves_before_home = 1;
    }
    s->y_um += delta_um;
}

static void on_enable(void *user, int enabled)
{
    sheet *s = user;

    s->enabled = enabled;
}

static int on_home(void *user)
{
    sheet *s = user;

    s->homes++;
    s->x_um = 0;
    return s->home_ok;
}

static void setup(emboss_pipeline *pipeline, sheet *s, char *status, size_t status_len)
{
    emboss_motor motor;

    memset(s, 0, sizeof *s);
    s->enabled = -1;
    s->home_ok = 1;
    s->pipeline = pipeline;
    memset(&motor, 0, sizeof motor);
    motor.user = s;
    motor.press = on_press;
    motor.travel_x = on_travel_x;
    motor.feed_y = on_feed_y;
    motor.set_enable = on_enable;
    motor.home = on_home;
    emboss_pipeline_init(pipeline, &motor, status, status_len);
}

static void feed_str(emboss_pipeline *pipeline, const char *text)
{
    emboss_pipeline_feed(pipeline, (const uint8_t *)text, strlen(text));
}

/* The line on the sheet reads as text, and nothing follows it. */
static void expect_line(const sheet *s, int line, const char *text, const char *message)
{
    size_t n = strlen(text);
    size_t i;

    for (i = 0; i < SHEET_CELLS; i++) {
        uint8_t want = 0;

        if (i < n) {
            (void)braillatron_brf_ascii_to_dot_mask(text[i], &want);
        }
        if (s->cells[line][i] != want) {
            fprintf(stderr, "FAIL: %s: line %d cell %zu is 0x%02x, want 0x%02x\n", message, line,
                    i, s->cells[line][i], want);
            failures++;
            return;
        }
    }
}

static void test_contract_helper(void)
{
    uint8_t mask = 0xFF;
    char printing[32];
    char fault_line[32];
    char tiny[4];
    size_t n;

    expect_true(braillatron_brf_ascii_to_dot_mask('A', &mask), "A is a cell");
    expect_true(mask == 0x01, "A is dot 1");
    expect_true(braillatron_brf_ascii_to_dot_mask('b', &mask), "lowercase b folds");
    expect_true(mask == 0x03, "b folds to dots 1-2");
    expect_true(braillatron_brf_ascii_to_dot_mask(' ', &mask), "space is a cell");
    expect_true(mask == 0, "space is a blank cell");
    expect_true(!braillatron_brf_ascii_to_dot_mask('\n', &mask), "newline is outside the table");

    n = braillatron_print_status_line(printing, sizeof printing, BRAILLATRON_JOB_PRINTING,
                                      BRAILLATRON_PRINT_FAULT_PAPER);
    expect_true(n == strlen("BRFSTAT printing\n") && strcmp(printing, "BRFSTAT printing\n") == 0,
                "printing status omits a fault token");
    n = braillatron_print_status_line(fault_line, sizeof fault_line, BRAILLATRON_JOB_FAULT,
                                      BRAILLATRON_PRINT_FAULT_PAPER);
    expect_true(n == strlen("BRFSTAT fault paper\n") &&
                    strcmp(fault_line, "BRFSTAT fault paper\n") == 0,
                "paper fault status");
    n = braillatron_print_status_line(tiny, sizeof tiny, BRAILLATRON_JOB_IDLE,
                                      BRAILLATRON_PRINT_FAULT_NONE);
    expect_true(n == 0, "short status buffer returns 0");
}

static void test_geometry(void)
{
#if EMBOSSER_VERSION == 2
    expect_true(EMBOSSER_LEFT_DELAY_UM == 24000, "the left column waits 24 mm");
    expect_true(EMBOSSER_LEFT_DELAY_CELLS == 4, "that is four cells");
#else
    expect_true(EMBOSSER_LEFT_DELAY_UM == 48000, "the left column waits 48 mm");
    expect_true(EMBOSSER_LEFT_DELAY_CELLS == 8, "that is eight cells");
#endif
    expect_true(EMBOSSER_LEFT_COLUMN(0x3F) == 7 && EMBOSSER_RIGHT_COLUMN(0x3F) == 7,
                "a full cell is all three dots in both columns");
    expect_true(EMBOSSER_LEFT_COLUMN(0x01) == 1 && EMBOSSER_RIGHT_COLUMN(0x08) == 1,
                "dots 1 and 4 are both the top of a column");
}

static void test_every_cell_lands_right(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    /* All 63 marked cells, on two lines. */
    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "!\"#$%&'()*+,-./0123456789:;<=>?\n@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_\n");
    expect_line(&s, 0, "!\"#$%&'()*+,-./0123456789:;<=>?", "first half of the table");
    expect_line(&s, 1, "@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_", "second half of the table");
}

static void test_one_press_per_cell(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "==========\n");
#if EMBOSSER_VERSION == 2
    expect_true(s.presses == 14, "ten full cells take ten presses and four to finish");
    expect_true(s.max_x_um == 13 * BRAILLATRON_CELL_PITCH_UM, "carriage goes four cells past");
#else
    expect_true(s.presses == 18, "ten full cells take ten presses and eight to finish");
    expect_true(s.max_x_um == 17 * BRAILLATRON_CELL_PITCH_UM, "carriage goes eight cells past");
#endif
    expect_true(emboss_pipeline_x_um(&pipeline) == 0, "newline returns the carriage");
    expect_line(&s, 0, "==========", "ten full cells");
}

static void test_spaces(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "  A  B C\n\nD\n");
    expect_line(&s, 0, "  A  B C", "spaces keep their width");
    expect_line(&s, 1, "", "an empty line stays empty");
    expect_line(&s, 2, "D", "the line after it");
}

static void test_full_line_fits_the_travel(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "=================================\n");
    expect_true(s.max_x_um == (EMBOSSER_VERSION == 2 ? 216000 : 240000),
                "33 cells need 240 mm, or 216 mm on version 2");
    expect_true(s.max_x_um <= EMBOSSER_CARRIAGE_TRAVEL_UM, "33 cells fit the carriage travel");
    expect_true(emboss_pipeline_page_line(&pipeline) == 1, "33 cells are one line");
}

static void test_long_line_wraps(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    /* 40 cells, as a file laid out for wide paper would have. */
    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "AAAAAAAAA BBBBBBBBB CCCCCCCCC DDDDDDDDDD\nE\n");
    expect_line(&s, 0, "AAAAAAAAA BBBBBBBBB CCCCCCCCC", "whole words stay on the line");
    expect_line(&s, 1, "DDDDDDDDDD", "the word that did not fit moves down");
    expect_line(&s, 2, "E", "the next line follows it");
    expect_true(s.max_x_um <= EMBOSSER_CARRIAGE_TRAVEL_UM, "no line overruns the carriage");
}

static void test_unbroken_line_splits(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "========================================\n");
    expect_line(&s, 0, "=================================", "33 cells first");
    expect_line(&s, 1, "=======", "the other seven next");
}

static void test_trailing_blanks_do_not_wrap(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "A                                       \nB\n");
    expect_line(&s, 0, "A", "padded line");
    expect_line(&s, 1, "B", "padding does not add a line");
}

static void test_page_length_is_exact(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];
    int page;
    int line;

    /* Seven pages: 27, 25, or 1 line each, all with a form feed. */
    setup(&pipeline, &s, status, sizeof status);
    for (page = 0; page < 7; page++) {
        int lines = (page % 3 == 0) ? 27 : (page % 3 == 1) ? 25 : 1;

        for (line = 0; line < lines; line++) {
            feed_str(&pipeline, "=\n");
        }
        feed_str(&pipeline, "\f");
        expect_true(s.y_um == (int64_t)(page + 1) * EMBOSSER_PAGE_LENGTH_UM,
                    "every page ends exactly on its perforation");
        expect_true(emboss_pipeline_state(&pipeline) == BRAILLATRON_JOB_DONE, "page is done");
    }
}

static void test_long_page_breaks_itself(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];
    int line;

    setup(&pipeline, &s, status, sizeof status);
    for (line = 0; line < 30; line++) {
        feed_str(&pipeline, "B\n");
    }
    expect_true(s.y_um == EMBOSSER_PAGE_LENGTH_UM + 3 * BRAILLATRON_LINE_ADVANCE_UM,
                "line 28 starts at the top of the next page");
    expect_line(&s, 26, "B", "line 27 is on the first page");
    expect_line(&s, 27, "B", "line 28 is the first line of page two");
}

static void test_header(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "BRF1 notes.brf\nA\f");
    expect_line(&s, 0, "A", "header text is not punched");
    expect_true(strcmp(emboss_pipeline_filename(&pipeline), "notes.brf") == 0,
                "header filename is recorded");
    expect_true(strcmp(status, "BRFSTAT done\n") == 0, "form feed completes the job");
    feed_str(&pipeline, "BRF1\ttwo.brf\nC\f");
    expect_line(&s, 27, "C", "a second job may have its own header");
    expect_true(strcmp(emboss_pipeline_filename(&pipeline), "two.brf") == 0, "tab header");
}

static void test_finish_ejects(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    expect_true(strcmp(status, "BRFSTAT idle\n") == 0, "init publishes idle");
    feed_str(&pipeline, "B");
    emboss_pipeline_finish(&pipeline);
    expect_line(&s, 0, "B", "a lone B is a cell once the job closes");
    expect_true(s.y_um == EMBOSSER_PAGE_LENGTH_UM, "the last sheet is ejected");
    expect_true(emboss_pipeline_state(&pipeline) == BRAILLATRON_JOB_DONE, "finish is done");
    emboss_pipeline_finish(&pipeline);
    expect_true(s.y_um == EMBOSSER_PAGE_LENGTH_UM, "finishing again feeds nothing");
}

static void test_homes_before_moving(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    expect_true(s.homes == 0, "power-up moves nothing");
    feed_str(&pipeline, "A\n");
    expect_true(s.homes == 1 && !s.moves_before_home, "homing comes before the first move");
    feed_str(&pipeline, "A\n");
    expect_true(s.homes == 1, "it homes once");

    setup(&pipeline, &s, status, sizeof status);
    s.home_ok = 0;
    feed_str(&pipeline, "A\n");
    expect_true(s.presses == 0 && s.y_um == 0, "a missing zero sensor stops the job");
    expect_true(strcmp(status, "BRFSTAT fault motion\n") == 0, "and says so");
}

static void test_stop_spoils_the_sheet(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    /* Stop lands with left columns still waiting, so cells are half made. */
    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "A\nB\n");
    s.fault_on_press = s.presses + 3;
    feed_str(&pipeline, "======\n");
    expect_true(strcmp(status, "BRFSTAT fault safety\n") == 0, "stop publishes safety");
    expect_true(s.enabled == 0, "stop drops motor enable");

    feed_str(&pipeline, "C\n");
    expect_true(s.homes == 1, "nothing moves while stopped");

    emboss_pipeline_clear_fault(&pipeline);
    expect_true(s.homes == 1 && s.y_um == 2 * BRAILLATRON_LINE_ADVANCE_UM,
                "clearing the fault moves nothing by itself");

    feed_str(&pipeline, "A\nB\n======\n");
    expect_true(s.homes == 2, "it finds zero again first");
    expect_line(&s, 27, "A", "the page starts over on a fresh sheet");
    expect_line(&s, 28, "B", "second line");
    expect_line(&s, 29, "======", "the interrupted line, whole this time");
    feed_str(&pipeline, "\f");
    expect_true(s.y_um == 2 * EMBOSSER_PAGE_LENGTH_UM, "paper is still on its perforation");
}

static void test_paper_runs_out(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];
    int64_t before;

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "A\nB\n");
    before = s.y_um;
    emboss_pipeline_set_paper_present(&pipeline, 0);
    feed_str(&pipeline, "C\n");
    expect_true(strcmp(status, "BRFSTAT fault paper\n") == 0, "paper fault status line");
    expect_true(s.y_um == before && s.enabled == 0, "paper fault moves nothing");
    emboss_pipeline_set_paper_present(&pipeline, 1);
    emboss_pipeline_clear_fault(&pipeline);
    feed_str(&pipeline, "A\n");
    expect_true(s.y_um == before + BRAILLATRON_LINE_ADVANCE_UM,
                "hand-loaded paper is at a page top, so nothing is ejected");
    expect_true(emboss_pipeline_page_line(&pipeline) == 1, "line count starts again");
}

static void test_raw_commands_cannot_overrun(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];
    int i;

    setup(&pipeline, &s, status, sizeof status);
    for (i = 0; i < 40; i++) {
        emboss_pipeline_cell(&pipeline, 0x3F);
    }
    expect_true(strcmp(status, "BRFSTAT fault overflow\n") == 0, "a 34th cell is a fault");
    expect_true(s.max_x_um <= EMBOSSER_CARRIAGE_TRAVEL_UM, "and the carriage stays in its travel");
}

static void test_cancel(void)
{
    emboss_pipeline pipeline;
    sheet s;
    char status[64];

    setup(&pipeline, &s, status, sizeof status);
    feed_str(&pipeline, "A\nBC ");
    emboss_pipeline_cancel(&pipeline);
    expect_true(strcmp(status, "BRFSTAT idle\n") == 0, "cancel goes idle");
    emboss_pipeline_form_feed(&pipeline);
    expect_true(s.y_um == EMBOSSER_PAGE_LENGTH_UM, "Paper then ejects that sheet and no more");
    feed_str(&pipeline, "D\n");
    expect_line(&s, 27, "D", "the next job starts on a clean page");
}

int main(void)
{
    test_contract_helper();
    test_geometry();
    test_every_cell_lands_right();
    test_one_press_per_cell();
    test_spaces();
    test_full_line_fits_the_travel();
    test_long_line_wraps();
    test_unbroken_line_splits();
    test_trailing_blanks_do_not_wrap();
    test_page_length_is_exact();
    test_long_page_breaks_itself();
    test_header();
    test_finish_ejects();
    test_homes_before_moving();
    test_stop_spoils_the_sheet();
    test_paper_runs_out();
    test_raw_commands_cannot_overrun();
    test_cancel();
    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("emboss_pipeline_test: ok\n");
    return 0;
}
