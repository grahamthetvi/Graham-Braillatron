#include "emboss_bench.h"

#include <stdio.h>
#include <string.h>

/* Types commands at the bench program and reads what it answers. */

typedef struct sim {
    uint64_t now;
    emboss_bench bench;
    int alarm_on[EMBOSS_SOCKETS];
    uint64_t alarm_at[EMBOSS_SOCKETS];
    int forward[EMBOSS_SOCKETS];
    int64_t at[EMBOSS_SOCKETS];
    int enabled;
    int steps_while_off;
    uint32_t mv;
    int dead;
    uint32_t reg[EMBOSS_SOCKETS][128];
    uint8_t count[EMBOSS_SOCKETS];
    const char *keys;
    int slow_keys; /* one key every half a second */
    uint64_t next_key;
    uint64_t power_off_at;
    char said[2048];
    size_t len;
} sim;

static int failures = 0;

static void expect(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static uint32_t ticks(void *user)
{
    return (uint32_t)((sim *)user)->now;
}

static uint64_t now_us(void *user)
{
    return ((sim *)user)->now / EMBOSS_TICKS_PER_US;
}

static void set_alarm(void *user, uint8_t socket, uint32_t tick)
{
    sim *s = user;
    int32_t wait = (int32_t)(tick - ticks(s));

    s->alarm_on[socket] = 1;
    s->alarm_at[socket] = s->now + (wait > 0 ? (uint64_t)wait : 0u);
}

static void clear_alarm(void *user, uint8_t socket)
{
    ((sim *)user)->alarm_on[socket] = 0;
}

static void step(void *user, uint8_t socket, int level)
{
    sim *s = user;

    if (level) {
        s->steps_while_off += !s->enabled;
        s->at[socket] += s->forward[socket] ? 1 : -1;
    }
}

static void direction(void *user, uint8_t socket, int forward)
{
    ((sim *)user)->forward[socket] = forward;
}

static void enable(void *user, int on)
{
    ((sim *)user)->enabled = on;
}

static int input(void *user, emboss_input which)
{
    const sim *s = user;
    int64_t angle = ((s->at[EMBOSS_STEPS_SOCKET_WHEEL_A] % 3200) + 3200) % 3200;

#if EMBOSSER_VERSION >= 3
    angle = (angle + 3200 - 1000) % 3200; /* wheel A's magnet passes 1000 steps after blank */
#endif
    return which == EMBOSS_INPUT_WHEEL_A && (angle <= 42 || angle >= 3158);
}

static uint32_t supply_mv(void *user)
{
    const sim *s = user;

    return s->power_off_at != 0 && s->now >= s->power_off_at ? 0 : s->mv;
}

static size_t link_read(void *user, uint8_t *data, size_t len)
{
    sim *s = user;

    if (len == 0 || s->keys == NULL || *s->keys == '\0' || s->now < s->next_key) {
        return 0;
    }
    data[0] = (uint8_t)*s->keys++;
    s->next_key = s->now + (s->slow_keys ? 5000000u : 0u);
    return 1;
}

static void link_write(void *user, const uint8_t *data, size_t len)
{
    sim *s = user;

    if (s->len + len < sizeof s->said) {
        memcpy(s->said + s->len, data, len);
        s->len += len;
        s->said[s->len] = '\0';
    }
}

static int driver(void *user, uint8_t socket, const uint8_t *data, size_t len, uint8_t *reply,
                  size_t want)
{
    sim *s = user;
    uint32_t value;

    if (s->dead == socket) {
        return 0;
    }
    if (len == TMC2209_WRITE_BYTES) {
        value = ((uint32_t)data[3] << 24) | ((uint32_t)data[4] << 16) | ((uint32_t)data[5] << 8) |
                data[6];
        s->reg[socket][data[2] & 0x7Fu] = (data[2] & 0x7Fu) == 1 ? 0 : value;
        s->count[socket]++;
        return 1;
    }
    tmc2209_write_frame(reply, data[2], data[2] == 2 ? s->count[socket] : s->reg[socket][data[2]]);
    reply[1] = 0xFF;
    reply[2] = data[2];
    reply[7] = tmc2209_crc(reply, 7);
    return want == TMC2209_REPLY_BYTES;
}

static void nothing(void *user)
{
    (void)user;
}

static void idle(void *user)
{
    sim *s = user;
    uint64_t end = s->now + 500;
    uint8_t i;

    for (i = 0; i < EMBOSS_SOCKETS; i++) { /* only one motor ever moves */
        while (s->alarm_on[i] && s->alarm_at[i] <= end) {
            if (s->alarm_at[i] > s->now) {
                s->now = s->alarm_at[i];
            }
            s->alarm_on[i] = 0;
            emboss_motion_alarm(&s->bench.machine.motion, i);
        }
    }
    s->now = s->now > end ? s->now : end;
}

/* Type keys, run for a while, and give what was said since. */
static const char *type(sim *s, const char *keys, uint32_t us)
{
    uint64_t end = s->now + (uint64_t)us * EMBOSS_TICKS_PER_US;

    s->len = 0;
    s->said[0] = '\0';
    s->keys = keys;
    while (s->now < end) {
        emboss_bench_run(&s->bench);
    }
    expect(!s->enabled, "the motors are off between commands");
    expect(s->steps_while_off == 0, "no pulse goes to a motor that is off");
    return s->said;
}

static void start(sim *s)
{
    emboss_machine_config config;
    emboss_hal hal = {.user = s,
                      .ticks = ticks,
                      .now_us = now_us,
                      .set_alarm = set_alarm,
                      .clear_alarm = clear_alarm,
                      .step = step,
                      .direction = direction,
                      .enable = enable,
                      .input = input,
                      .supply_mv = supply_mv,
                      .link_read = link_read,
                      .link_write = link_write,
                      .driver = driver,
                      .lock = nothing,
                      .unlock = nothing,
                      .idle = idle};

    memset(s, 0, sizeof *s);
    s->mv = 24000;
    s->at[EMBOSS_STEPS_SOCKET_WHEEL_A] = 900;
    emboss_machine_slow(&config);
    emboss_bench_init(&s->bench, &config, &hal);
}

/* The motor numbers here are the V2.3's. Version 3's board prints one less. */
static const char *motor(const char *before, const char *number, const char *after)
{
    static char text[4][64];
    static int next;

    next = (next + 1) % 4;
    (void)snprintf(text[next], sizeof text[next], "%s%d%s", before,
                   number[0] - '0' - (EMBOSSER_VERSION == 2 ? 0 : 1), after);
    return text[next];
}

int main(void)
{
    static sim s;

    start(&s);
    expect(strstr(type(&s, "help\r", 100000), motor("turn ", "3", " 3200")) != NULL,
           "help explains the commands");
    expect(strstr(type(&s, "sensors\r\n", 100000), "Motor supply, X_MAX: 240") != NULL,
           "sensors shows the supply");
    expect(strstr(s.said, EMBOSSER_VERSION == 2 ? "Pins, Z_MIN: not clear" : "Die, Z_MIN: not up") !=
               NULL,
           "and the press sensor");

    expect(strstr(type(&s, motor("turn ", "3", " 3200\r"), 2000000), "Done. 3200 steps") != NULL, "one turn");
    expect(s.at[3] == 3200, "is one turn");
    (void)type(&s, motor("turn ", "3", " -3200\r"), 2000000);
    expect(s.at[3] == 0, "and back");

    s.slow_keys = 1; /* so the space comes while it turns */
    (void)type(&s, motor("turn ", "7", " 32000\r "), 12000000);
    s.slow_keys = 0;
    expect(strstr(s.said, "Stopped after") != NULL && s.at[7] > 0 && s.at[7] < 3200,
           "any key stops it");

    s.power_off_at = s.now + 2000000u * EMBOSS_TICKS_PER_US;
    (void)type(&s, motor("turn ", "6", " 32000\r"), 4000000);
    expect(strstr(s.said, "Stopped after") != NULL, "losing motor power stops it");
    expect(strstr(type(&s, motor("turn ", "6", " 100\r"), 100000), "No motor power") != NULL,
           "and it does not start without power");
    s.power_off_at = 0;

    expect(strstr(type(&s, motor("home ", "5", "\r"), 9000000), "Found zero") != NULL, "a wheel finds zero");
    expect((s.at[5] + 1) % 3200 >= 0 && (s.at[5] + 1) % 3200 <= 2, "in the middle of its notch");
    expect(strstr(type(&s, motor("home ", "6", "\r"), 9000000), "Did not find zero") != NULL,
           "and says so when it cannot");

    expect(strstr(type(&s, motor("turn ", "2", " 100\r"), 100000), "Type a motor") != NULL, "no other motors");
    expect(strstr(type(&s, motor("turn ", "3", " 99999\r"), 100000), "Type a motor") != NULL, "no huge moves");
    expect(strstr(type(&s, motor("turn ", "3", " 9999999999999\r"), 100000), "Type a motor") != NULL,
           "or nonsense");

    s.dead = 4;
    (void)type(&s, motor("turn ", "3", " 100\r"), 1000000);
    expect(strstr(s.said, motor("driver in M", "4", "")) != NULL && s.at[3] == 0, "it names a missing driver");

    if (failures != 0) {
        fprintf(stderr, "emboss_bench_test: %d failed\n", failures);
        return 1;
    }
    printf("emboss_bench_test: ok\n");
    return 0;
}
