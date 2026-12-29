#include "emboss_bench.h"

#include <string.h>

#define BENCH_ACCEL 16000u
#define BENCH_SPEED 3200u /* one turn a second */
#define MOST_STEPS 32000  /* ten turns */
/* The Spider V3.0 prints M2 to M6 where the V2.3 prints M3 to M7. */
#define BOARD_LABEL (EMBOSSER_VERSION == 2 ? 0 : 1)

static void say(emboss_bench *bench, const char *text)
{
    const emboss_hal *hal = &bench->machine.hal;

    hal->link_write(hal->user, (const uint8_t *)text, strlen(text));
}

static void say_number(emboss_bench *bench, int32_t n)
{
    char text[12];
    char *at = text + sizeof text - 1;
    uint32_t left = n < 0 ? 0u - (uint32_t)n : (uint32_t)n;

    *at = '\0';
    do {
        *--at = (char)('0' + left % 10u);
        left /= 10u;
    } while (left != 0);
    if (n < 0) {
        *--at = '-';
    }
    say(bench, at);
}

static uint32_t supply(const emboss_bench *bench)
{
    return bench->machine.hal.supply_mv(bench->machine.hal.user);
}

static void stop(emboss_bench *bench)
{
    emboss_motion_halt(&bench->machine.motion);
    bench->stopped = 1;
}

/* Runs all the time, also while a motor turns. */
static void service(void *user)
{
    emboss_bench *bench = user;
    const emboss_hal *hal = &bench->machine.hal;
    uint8_t key;

    if (emboss_motion_moving(&bench->machine.motion)) {
        if (hal->link_read(hal->user, &key, 1) != 0 ||
            supply(bench) < bench->machine.config.power_off_mv) {
            stop(bench);
        }
    } else {
        while (!bench->ready && hal->link_read(hal->user, &key, 1) != 0) {
            if (key == '\r' || key == '\n') {
                bench->line[bench->len] = '\0';
                bench->ready = bench->len > 0;
                bench->len = 0;
            } else if (key == 8 || key == 127) {
                bench->len -= bench->len > 0;
            } else if (bench->len + 1 < sizeof bench->line) {
                bench->line[bench->len++] = (char)key;
            }
        }
    }
    hal->idle(hal->user);
}

static int always(void *user)
{
    (void)user;
    return 1;
}

static void help(emboss_bench *bench)
{
    say(bench, "Loose motors only, with nothing on their shafts.\r\n"
               "sensors        read every sensor and the motor supply\r\n"
               "drivers        set up the five motor drivers and check them\r\n"
#if EMBOSSER_VERSION >= 3
               "turn 2 3200    turn motor M2 by 3200 steps, one turn. -3200 goes back.\r\n"
               "home 4         find zero on motor M4. Works for 2, 4, 5 and 6.\r\n"
               "Numbers are the Spider V3.0's. On a V2.3 they are one higher.\r\n"
#else
               "turn 3 3200    turn motor M3 by 3200 steps, one turn. -3200 goes back.\r\n"
               "home 5         find zero on motor M5. Works for 3, 5, 6 and 7.\r\n"
#endif
               "Any key stops a motor.\r\n");
}

static void sensors(emboss_bench *bench)
{
    static const char *const names[EMBOSS_INPUTS][3] = {
#if EMBOSSER_VERSION >= 3
        {"Wheel magnets, X_MIN: ", "none, or unplugged", "one is at the sensor"},
        {"Die, Z_MIN: ", "not up, or unplugged", "up"},
        {"Head start, Z_MAX: ", "away from it", "at it, or unplugged"},
#else
        {"Wheel A zero, X_MIN: ", "dark, or unplugged", "in the notch"},
        {"Wheel B zero, Y_MIN: ", "dark, or unplugged", "in the notch"},
        {"Pins, Z_MIN: ", "not clear, or unplugged", "clear"},
        {"Carriage switch, Z_MAX: ", "not pressed", "pressed, or unplugged"},
#endif
        {"Paper, Y_MAX: ", "none, or unplugged", "present"}};
    const emboss_hal *hal = &bench->machine.hal;
    int i;

    for (i = 0; i < EMBOSS_INPUTS; i++) {
        say(bench, names[i][0]);
        say(bench, names[i][hal->input(hal->user, (emboss_input)i) ? 2 : 1]);
        say(bench, "\r\n");
    }
    say(bench, "Motor supply, X_MAX: ");
    say_number(bench, (int32_t)(supply(bench) / 100u));
    say(bench, " tenths of a volt\r\n");
}

static int drivers(emboss_bench *bench)
{
    uint8_t socket;
    int ok = emboss_machine_set_up_drivers(&bench->machine);

    for (socket = EMBOSS_STEPS_SOCKET_X; !ok && socket <= EMBOSS_STEPS_SOCKET_PRESS; socket++) {
        if (!emboss_machine_driver_ok(&bench->machine, socket)) {
            say(bench, "No good answer from the driver in M");
            say_number(bench, socket - BOARD_LABEL);
            say(bench, "\r\n");
        }
    }
    say(bench, ok ? "All five drivers are set up.\r\n" : "Motors stay off.\r\n");
    return ok;
}

static int read_number(const char **text, int32_t *n)
{
    const char *at = *text;
    int minus;
    int digits = 0;

    while (*at == ' ') {
        at++;
    }
    minus = *at == '-';
    at += minus;
    for (*n = 0; *at >= '0' && *at <= '9' && digits < 7; at++, digits++) {
        *n = *n * 10 + (*at - '0');
    }
    *n = minus ? -*n : *n;
    *text = at;
    return digits > 0;
}

static int motors_on(emboss_bench *bench)
{
    emboss_board board;

    if (supply(bench) < bench->machine.config.power_on_mv) {
        say(bench, "No motor power. Press Go first.\r\n");
        return 0;
    }
    if (!drivers(bench)) {
        return 0;
    }
    emboss_motion_as_board(&bench->machine.motion, &board);
    bench->machine.motion.allowed = 1;
    bench->stopped = 0;
    board.set_enable(board.user, 1);
    return 1;
}

static void motors_off(emboss_bench *bench)
{
    emboss_board board;

    emboss_motion_as_board(&bench->machine.motion, &board);
    board.set_enable(board.user, 0);
    bench->machine.motion.allowed = 0;
}

static void turn(emboss_bench *bench, const char *text)
{
    emboss_axis_state *axis;
    int32_t socket;
    int32_t steps;
    int32_t from;

#if EMBOSSER_VERSION == 2
    if (!read_number(&text, &socket) || !read_number(&text, &steps) || socket < 3 || socket > 7 ||
        steps == 0 || steps > MOST_STEPS || steps < -MOST_STEPS) {
        say(bench, "Type a motor from 3 to 7, then steps up to 32000.\r\n");
        return;
    }
#else
    if (!read_number(&text, &socket) || !read_number(&text, &steps) || socket < 2 || socket > 6 ||
        steps == 0 || steps > MOST_STEPS || steps < -MOST_STEPS) {
        say(bench, "Type a motor from 2 to 6, then steps up to 32000.\r\n");
        return;
    }
    socket += BOARD_LABEL;
#endif
    if (!motors_on(bench)) {
        return;
    }
    axis = &bench->machine.motion.axis[socket];
    from = axis->at;
    (void)emboss_motion_move_and_wait(&bench->machine.motion, (uint8_t)socket, steps, BENCH_ACCEL,
                                      BENCH_SPEED);
    motors_off(bench);
    say(bench, bench->stopped ? "Stopped after " : "Done. ");
    say_number(bench, axis->at - from);
    say(bench, " steps. One turn is 3200.\r\n");
}

static void home(emboss_bench *bench, const char *text)
{
    int32_t socket;
    int ok;

#if EMBOSSER_VERSION == 2
    if (!read_number(&text, &socket) || socket < 3 || socket > 7 || socket == 4) {
        say(bench, "Type 3, 5, 6 or 7.\r\n");
        return;
    }
#else
    if (!read_number(&text, &socket) || socket < 2 || socket > 6 || socket == 3) {
        say(bench, "Type 2, 4, 5 or 6.\r\n");
        return;
    }
    socket += BOARD_LABEL;
#endif
    if (!motors_on(bench)) {
        return;
    }
    ok = socket == EMBOSS_STEPS_SOCKET_X
             ? emboss_motion_home_carriage(&bench->machine.motion)
             : emboss_motion_home_turning(&bench->machine.motion, (uint8_t)socket);
    ok = ok && !bench->stopped;
    motors_off(bench);
    say(bench, ok ? "Found zero.\r\n" : "Did not find zero.\r\n");
}

void emboss_bench_init(emboss_bench *bench, const emboss_machine_config *config,
                       const emboss_hal *hal)
{
    memset(bench, 0, sizeof *bench);
    bench->machine.config = *config;
    bench->machine.hal = *hal;
    emboss_motion_init(&bench->machine.motion, hal, &config->homing, service, always, bench);
    bench->machine.motion.bench = 1;
#if EMBOSSER_VERSION == 2
    say(bench, "Embosser bench test. Type help, then Enter.\r\n");
#else
    say(bench, "Embosser version 3 bench test. Type help, then Enter.\r\n");
#endif
}

void emboss_bench_run(emboss_bench *bench)
{
    const char *line = bench->line;

    service(bench);
    if (!bench->ready) {
        return;
    }
    if (strcmp(line, "sensors") == 0) {
        sensors(bench);
    } else if (strcmp(line, "drivers") == 0) {
        (void)drivers(bench);
    } else if (strncmp(line, "turn ", 5) == 0) {
        turn(bench, line + 5);
    } else if (strncmp(line, "home ", 5) == 0) {
        home(bench, line + 5);
    } else {
        help(bench);
    }
    bench->ready = 0;
}
