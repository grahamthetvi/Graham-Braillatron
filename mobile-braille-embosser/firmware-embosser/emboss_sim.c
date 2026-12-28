#include "emboss_sim.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int failures = 0;

void expect(int ok, const char *message)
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

#if EMBOSSER_VERSION >= 3
/* Magnetic sensors: on when the magnet is near, off only when it is further away. */
static void see_magnets(sim *s)
{
    int64_t a = llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_WHEEL_A] - MAGNET_A));
    int64_t b = llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_WHEEL_B] - MAGNET_B));
    int64_t near = a < b ? a : b;
    int64_t die = llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_PRESS]));

    s->magnet_seen = near <= (s->magnet_seen ? MAGNET_OFF : MAGNET_ON);
    s->die_seen = die <= (s->die_seen ? s->press_off : PRESS_ON);
}
#endif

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

void set_power(sim *s, uint32_t mv)
{
    if (mv < 5000 && s->mv >= 5000) {
        driver_forget(s);
        s->stop_at = s->now;
        s->feeding_at_stop = s->machine.motion.axis[EMBOSS_STEPS_SOCKET_Y].active;
    }
    s->mv = mv;
}

static void move_step(sim *s, uint8_t socket, int level)
{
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
        if (socket == s->close_socket && s->steps[socket] == s->close_at) {
            s->at[EMBOSS_STEPS_SOCKET_PRESS] += 1600;
        }
        s->blink += socket == s->close_socket && s->steps[socket] == s->blink_at;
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

static void hal_step(void *user, uint8_t socket, int level)
{
    move_step(user, socket, level);
#if EMBOSSER_VERSION >= 3
    see_magnets(user);
#endif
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
#if EMBOSSER_VERSION >= 3
    case EMBOSS_INPUT_WHEEL_A:
        see_magnets(s);
        return s->magnet_seen;
#else
    case EMBOSS_INPUT_WHEEL_A:
        return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_WHEEL_A])) <= WHEEL_NOTCH;
    case EMBOSS_INPUT_WHEEL_B:
        return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_WHEEL_B])) <= WHEEL_NOTCH;
#endif
    case EMBOSS_INPUT_PINS_CLEAR:
        if (s->blink > 0 && s->stepping) {
            s->blink--;
            return 0;
        }
#if EMBOSSER_VERSION >= 3
        see_magnets(s);
        return s->die_seen;
#else
        return llabs(wrap(s->at[EMBOSS_STEPS_SOCKET_PRESS])) <= NOTCH_HALF;
#endif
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

void to_spider(void *user, const uint8_t *data, size_t len)
{
    sim *s = user;
    size_t i;
    size_t bad = s->spoil_to == 1 ? len / 2 : len;

    s->spoil_to -= s->spoil_to > 0;
    if (s->spoil_op != 0 && s->spoil_op == data[1]) {
        s->spoil_op = 0;
        bad = len / 2;
    }
    for (i = 0; i < len && !s->link_cut; i++) {
        expect(s->pipe_in - s->pipe_out < PIPE, "the wire holds what was sent");
        s->pipe[s->pipe_in++ % PIPE] = i == bad ? data[i] ^ 0x10 : data[i];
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
    uint8_t copy[16];
    size_t i;

    memcpy(copy, data, len);
    if (s->spoil_from == 1) {
        copy[len / 2] ^= 0x10;
    }
    s->spoil_from -= s->spoil_from > 0;
    if (s->spoil_status != 0 && data[1] == EMBOSS_LINK_OP_STATUS && data[3] == s->spoil_status - 1) {
        copy[3] ^= 0x10;
        s->spoil_status = 0;
    }
    data = copy;
    if (s->answer != NULL) {
        s->answer(s, data, len);
        return;
    }
    for (i = 0; i < len; i++) {
        uint8_t opcode = 0;
        uint8_t payload[EMBOSS_LINK_MAX_PAYLOAD] = {0};
        uint8_t got = 0;

        if (!embosser_link_parser_feed(&s->back, data[i], &opcode, payload, &got)) {
            continue;
        }
        if (opcode == EMBOSS_LINK_OP_REPORT && !s->link_cut) {
            emboss_radio_on_report(&s->radio, payload, got);
        }
        if (opcode == EMBOSS_LINK_OP_STATUS) {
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
        s->stepping = 1;
        emboss_motion_alarm(&s->machine.motion, (uint8_t)next);
        s->stepping = 0;
    }
    if (s->now < end) {
        s->now = end;
    }
    if (s->tick != NULL) {
        s->tick(s);
        return;
    }
    if (s->beating && s->now >= s->beat_at) {
        s->beat_at = s->now + 250000u * TICK;
        emboss_radio_heartbeat(&s->radio);
    }
}

/* ---------------------------------------------------------------- helpers */

void start(sim *s, void (*speeds)(emboss_machine_config *))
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
#if EMBOSSER_VERSION >= 3
    s->press_off = PRESS_OFF;
#endif
    s->beating = 1;
    s->late_ticks = 20;
    embosser_link_parser_init(&s->back);
    emboss_radio_init(&s->radio, to_spider, s);
    speeds(&config);
    emboss_machine_init(&s->machine, &config, &hal);
}

void run_us(sim *s, uint64_t us)
{
    uint64_t end = s->now + us * TICK;

    while (s->now < end) {
        emboss_machine_run(&s->machine);
    }
}

void expect_page(const sim *s, int page, const char *text, const char *message)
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

void expect_safe(const sim *s, const char *message)
{
    char line[160];

    (void)snprintf(line, sizeof line, "%s: nothing moves while the pins are in the paper", message);
    expect(s->moved_in_paper == 0, line);
    (void)snprintf(line, sizeof line, "%s: no pulses 1 ms after motor power goes", message);
    expect(s->unpowered_steps == 0, line);
}
