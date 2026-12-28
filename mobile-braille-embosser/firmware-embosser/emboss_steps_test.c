#include "emboss_pipeline.h"
#include "emboss_steps.h"

#include <stdio.h>
#include <string.h>

#define MAX_CMDS 64

typedef struct step_cmd {
    uint8_t socket;
    int32_t steps;
} step_cmd;

typedef struct recorder {
    step_cmd cmds[MAX_CMDS];
    size_t count;
    int64_t total[8];
    emboss_steps *steps;
} recorder;

static int failures = 0;

static void expect_true(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static void on_step(void *user, uint8_t socket, int32_t steps)
{
    recorder *rec = user;

    if (socket >= 8) {
        expect_true(0, "a socket the board does not have");
        return;
    }
    if (rec->count < MAX_CMDS) {
        rec->cmds[rec->count].socket = socket;
        rec->cmds[rec->count].steps = steps;
    }
    rec->count++;
    rec->total[socket] += steps;
}

static emboss_axis_drive axis_drive(uint32_t rotation_um)
{
    emboss_axis_drive drive;

    drive.rotation_distance_um = rotation_um;
    drive.full_steps_per_rev = EMBOSS_STEPS_FULL_STEPS_PER_REV;
    drive.microsteps = EMBOSS_STEPS_MICROSTEPS;
    return drive;
}

static int on_home(void *user)
{
    emboss_steps_homed(user);
    return 1;
}

static void setup(emboss_pipeline *pipeline, emboss_steps *steps, recorder *rec, char *status,
                  size_t status_len)
{
    emboss_motor motor;
    emboss_axis_drive x_drive = axis_drive(EMBOSS_STEPS_X_ROTATION_UM);
    emboss_axis_drive y_drive = axis_drive(EMBOSS_STEPS_Y_ROTATION_UM);

    memset(rec, 0, sizeof *rec);
    rec->steps = steps;
    emboss_steps_init(steps, &x_drive, &y_drive, on_step, rec);
    emboss_steps_as_motor(steps, &motor);
    motor.home = on_home;
    emboss_pipeline_init(pipeline, &motor, status, status_len);
}

static void feed_str(emboss_pipeline *pipeline, const char *text)
{
    emboss_pipeline_feed(pipeline, (const uint8_t *)text, strlen(text));
}

static void expect_seq(const recorder *rec, const step_cmd *seq, size_t n, const char *message)
{
    size_t i;

    if (rec->count != n) {
        fprintf(stderr, "FAIL: %s (got %zu commands, want %zu)\n", message, rec->count, n);
        failures++;
        return;
    }
    for (i = 0; i < n; i++) {
        if (rec->cmds[i].socket != seq[i].socket || rec->cmds[i].steps != seq[i].steps) {
            fprintf(stderr, "FAIL: %s at %zu got socket %u steps %d\n", message, i,
                    rec->cmds[i].socket, rec->cmds[i].steps);
            failures++;
            return;
        }
    }
}

static void test_step_formula(void)
{
    emboss_axis_drive x_drive = axis_drive(EMBOSS_STEPS_X_ROTATION_UM);
    emboss_axis_drive y_drive = axis_drive(EMBOSS_STEPS_Y_ROTATION_UM);

    expect_true(emboss_steps_from_um(6000, &x_drive) == 480, "one cell is 480 steps");
    expect_true(emboss_steps_from_um(24000, &x_drive) == 1920, "four cells are 1920 steps");
    expect_true(emboss_steps_from_um(-6000, &x_drive) == -480, "and the same going back");
#if EMBOSSER_VERSION == 2
    expect_true(emboss_steps_from_um(10000, &y_drive) == 1008, "one line rounds up to 1008");
    expect_true(emboss_steps_from_um(31750, &y_drive) == 3200, "one tractor turn is 3200");
#else
    expect_true(emboss_steps_from_um(10000, &y_drive) == 252, "one line rounds up to 252");
    expect_true(emboss_steps_from_um(127000, &y_drive) == 3200, "one tractor turn is 3200");
#endif
    expect_true(EMBOSS_STEPS_PER_FACE == 400, "one side of a wheel is 25 full steps");
}

static void test_wheel_sides(void)
{
    /* Sides in order: blank, 1, 2, 12, 3, 123, 13, 23. */
    static const uint8_t order[8] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x7, 0x5, 0x6};
    int side;

    for (side = 0; side < 8; side++) {
        expect_true(emboss_steps_face_of(order[side]) == side, "side order matches the wheel");
    }
}

#if EMBOSSER_VERSION == 2
#define WAIT_STEPS 1920 /* four cells */
#define LINE_STEPS 1008
#else
#define WAIT_STEPS 3840 /* eight cells */
#define LINE_STEPS 252
#endif

static void test_letter_b(void)
{
    emboss_pipeline pipeline;
    emboss_steps steps;
    recorder rec;
    char status[64];
    /* B is dots 1, 2: left column only, so it waits for wheel A. */
    static const step_cmd seq[] = {
        {EMBOSS_STEPS_SOCKET_X, WAIT_STEPS},
        {EMBOSS_STEPS_SOCKET_WHEEL_A, 1200},
        {EMBOSS_STEPS_SOCKET_PRESS, 3200},
        {EMBOSS_STEPS_SOCKET_X, -WAIT_STEPS},
        {EMBOSS_STEPS_SOCKET_Y, LINE_STEPS},
    };

    setup(&pipeline, &steps, &rec, status, sizeof status);
    feed_str(&pipeline, "B\n");
    expect_seq(&rec, seq, sizeof seq / sizeof seq[0], "B is one press, once wheel A gets there");
}

static void test_wheels_turn_the_short_way(void)
{
    emboss_pipeline pipeline;
    emboss_steps steps;
    recorder rec;
    char status[64];
    /* One cell with dots 4, 5, 6 and one with dots 5, 6: sides 5 then 7. */
    static const step_cmd seq[] = {
        {EMBOSS_STEPS_SOCKET_WHEEL_B, -1200},
        {EMBOSS_STEPS_SOCKET_PRESS, 3200},
        {EMBOSS_STEPS_SOCKET_X, 480},
        {EMBOSS_STEPS_SOCKET_WHEEL_B, 800},
        {EMBOSS_STEPS_SOCKET_PRESS, 3200},
    };

    setup(&pipeline, &steps, &rec, status, sizeof status);
    emboss_pipeline_cell(&pipeline, 0x38);
    emboss_pipeline_cell(&pipeline, 0x30);
    expect_seq(&rec, seq, sizeof seq / sizeof seq[0], "wheel B turns the short way round");
}

static void test_paper_feed_never_drifts(void)
{
    emboss_pipeline pipeline;
    emboss_steps steps;
    recorder rec;
    emboss_axis_drive y_drive = axis_drive(EMBOSS_STEPS_Y_ROTATION_UM);
    char status[64];
    int page;
    int line;

    setup(&pipeline, &steps, &rec, status, sizeof status);
    for (page = 0; page < 40; page++) {
        for (line = 0; line < 25; line++) {
            feed_str(&pipeline, "=\n");
        }
        feed_str(&pipeline, "\f");
    }
    expect_true(rec.total[EMBOSS_STEPS_SOCKET_Y] ==
                    emboss_steps_from_um((int64_t)40 * EMBOSSER_PAGE_LENGTH_UM, &y_drive),
                "forty pages are within half a step");
    expect_true(rec.total[EMBOSS_STEPS_SOCKET_Y] == (EMBOSSER_VERSION == 2 ? 1126400 : 281600),
                "40 x 2.2 turns x 3200, or 8.8 turns on version 2");
    expect_true(rec.total[EMBOSS_STEPS_SOCKET_X] == 0, "the carriage is back at zero");
}

static void test_home_resets_the_wheels(void)
{
    emboss_pipeline pipeline;
    emboss_steps steps;
    recorder rec;
    char status[64];

    setup(&pipeline, &steps, &rec, status, sizeof status);
    emboss_pipeline_cell(&pipeline, 0x08);
    expect_true(steps.face_b == 1, "wheel B is on side 1");
    emboss_pipeline_safety_cut(&pipeline);
    emboss_pipeline_clear_fault(&pipeline);
    rec.count = 0;
    emboss_pipeline_cell(&pipeline, 0x08);
    expect_true(rec.cmds[1].socket == EMBOSS_STEPS_SOCKET_WHEEL_B && rec.cmds[1].steps == 400,
                "after a stop it turns from the blank side again");
}

int main(void)
{
    test_step_formula();
    test_wheel_sides();
    test_letter_b();
    test_wheels_turn_the_short_way();
    test_paper_feed_never_drifts();
    test_home_resets_the_wheels();
    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("emboss_steps_test: ok\n");
    return 0;
}
