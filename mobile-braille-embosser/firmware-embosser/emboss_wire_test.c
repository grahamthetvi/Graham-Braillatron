#include "emboss_tmc2209.h"
#include "emboss_wire.h"

#include <stdio.h>
#include <string.h>

/*
 * The one wire to a motor driver, and a pretend driver at the other end of it.
 * Times are in ticks. The pretend driver follows the TMC2209 data sheet: it
 * waits before it answers, and lets go of the wire four bits after its last
 * stop bit. How long before its start bit it takes hold of the wire is not in
 * the data sheet, so that is varied.
 */

#define BIT ((long)EMBOSS_WIRE_BIT)
#define NEVER 0x7fffffffL

static int failures = 0;

static void expect(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static struct {
    long now;
    uint32_t clock_start; /* so that the clock can roll over in the middle */
    int driving;
    int level;
    long changed[400]; /* what the chip sent: the time of each bit it drove */
    int sent[400];
    int sends;
    long listening;   /* since when */
    /* the pretend driver */
    int answers;
    long delay;       /* from the end of the request to its start bit */
    long lead;        /* takes hold of the wire this long before that */
    long bit;         /* its bit time */
    long sag;         /* a wire nobody drives goes low this long after */
    uint8_t reply[8];
    int bad_stop;     /* this byte's stop bit is low, or -1 */
    int clash;        /* both ends drove the wire at once */
} w;

static int driver_level(long t) /* -1 if it has let go */
{
    long at = t - w.delay;
    long n;
    int byte;
    int bit;

    if (!w.answers || at < -w.lead || at >= (80 + 4) * w.bit) {
        return -1;
    }
    n = at / w.bit;
    if (at < 0 || n >= 80) {
        return 1;
    }
    byte = (int)(n / 10);
    bit = (int)(n % 10);
    if (bit == 0) {
        return 0;
    }
    if (bit == 9) {
        return byte != w.bad_stop;
    }
    return (w.reply[byte] >> (bit - 1)) & 1;
}

static void pass_time(void)
{
    w.now += 3;
    if (w.driving && w.listening != NEVER && driver_level(w.now - w.listening) >= 0) {
        w.clash = 1;
    }
}

static uint32_t sim_ticks(void *user)
{
    (void)user;
    pass_time();
    return w.clock_start + (uint32_t)w.now;
}

static void sim_drive(void *user, int high)
{
    (void)user;
    if (w.sends < 400) {
        w.changed[w.sends] = w.now;
        w.sent[w.sends++] = high;
    }
    w.driving = 1;
    w.level = high;
    pass_time();
}

static void sim_listen(void *user)
{
    (void)user;
    w.driving = 0;
    w.listening = w.now;
}

static int sim_read(void *user)
{
    int level;

    (void)user;
    pass_time();
    if (w.driving) {
        return w.level;
    }
    level = driver_level(w.now - w.listening);
    return level >= 0 ? level : w.now - w.listening < w.sag;
}

static const emboss_wire wire = {NULL, sim_ticks, sim_drive, sim_listen, sim_read};

static void plug_in(void)
{
    memset(&w, 0, sizeof w);
    w.clock_start = 0xFFFFF000u;
    w.driving = 1;
    w.level = 1;
    w.listening = NEVER;
    w.answers = 1;
    w.delay = 24 * BIT;
    w.lead = BIT;
    w.bit = BIT;
    w.sag = NEVER;
    w.bad_stop = -1;
    w.reply[0] = 0x05u;
    w.reply[1] = 0xFFu;
    w.reply[2] = 0x6Cu;
    w.reply[3] = 0x15u;
    w.reply[4] = 0x00u;
    w.reply[5] = 0xFFu;
    w.reply[6] = 0x53u;
    w.reply[7] = tmc2209_crc(w.reply, 7);
}

/* 1 for the right answer, 0 for none, -1 for a wrong one that was believed. */
static int ask(void)
{
    uint8_t frame[TMC2209_READ_BYTES];
    uint8_t reply[TMC2209_REPLY_BYTES] = {0};
    uint32_t value = 0;

    tmc2209_read_frame(frame, 0x6Cu);
    if (!emboss_wire_exchange(&wire, frame, sizeof frame, reply, sizeof reply) ||
        !tmc2209_reply(reply, 0x6Cu, &value)) {
        return 0;
    }
    return value == 0x1500FF53u ? 1 : -1;
}

static void expect_left_high(const char *message)
{
    expect(w.driving && w.level, message);
    expect(!w.clash, "the chip and the driver never drive the wire at once");
}

static void test_sending(void)
{
    uint8_t frame[TMC2209_WRITE_BYTES];
    int i;
    int bit;
    int right = 1;

    plug_in();
    w.answers = 0;
    tmc2209_write_frame(frame, 0x10u, 0x00081234u);
    expect(emboss_wire_exchange(&wire, frame, sizeof frame, NULL, 0), "a write needs no answer");
    expect_left_high("the wire is high after a write");
    expect(w.sends == 81 && w.sent[0] == 1, "the wire is high, and then 8 bytes of 10 bits go out");
    expect(w.changed[1] - w.changed[0] >= 4 * BIT, "the wire is high for a while first");
    for (i = 0; i < 8; i++) {
        for (bit = 0; bit < 10; bit++) {
            int want = bit == 0 ? 0 : bit == 9 ? 1 : (frame[i] >> (bit - 1)) & 1;
            long late = w.changed[1 + i * 10 + bit] - w.changed[1] - (i * 10 + bit) * BIT;

            right = right && w.sent[1 + i * 10 + bit] == want && late > -10 && late < 10;
        }
    }
    expect(right, "every bit is right and on time");
    expect(w.now - w.changed[80] >= BIT - 10, "the last stop bit is whole");
}

static void test_answers(void)
{
    static const long delays[] = {8, 24}; /* as it wakes up, and as we set it */
    size_t d;
    long sag;
    long percent;

    for (d = 0; d < 2; d++) {
        plug_in();
        w.delay = delays[d] * BIT;
        expect(ask() == 1, "an answer is read when the wire stays high");
        expect_left_high("the wire is high after an answer");

        /* Sagging at any time up to just before the driver takes hold. */
        for (sag = 0; sag <= w.delay - 3 * BIT; sag += BIT / 5) {
            plug_in();
            w.delay = delays[d] * BIT;
            w.sag = sag;
            expect(ask() == 1, "an answer is read after the wire has sagged");
            expect_left_high("the wire is high after an answer on a sagging wire");
        }
        /* Later than that, or a driver that takes hold late: no answer is fine, but
         * never a wrong one. */
        for (; sag <= w.delay + 2 * BIT; sag += BIT / 5) {
            plug_in();
            w.delay = delays[d] * BIT;
            w.sag = sag;
            expect(ask() >= 0, "a late sag never gives a wrong answer");
            expect_left_high("the wire is high after a late sag");
        }
        for (sag = 0; sag <= BIT; sag += BIT / 10) {
            plug_in();
            w.delay = delays[d] * BIT;
            w.sag = 0;
            w.lead = sag;
            expect(ask() >= 0, "a driver that takes hold late never gives a wrong answer");
            expect_left_high("the wire is high after a driver took hold late");
        }
    }
    for (percent = 97; percent <= 103; percent++) {
        plug_in();
        w.bit = BIT * percent / 100;
        w.sag = 0;
        expect(ask() == 1, "a driver whose clock is 3 percent out is understood");
        expect_left_high("the wire is high after a driver with its own pace");
    }
}

static void test_trouble(void)
{
    long sag;
    int i;

    for (sag = 0; sag < 2; sag++) { /* an empty socket, with and without a pull-down */
        plug_in();
        w.answers = 0;
        w.sag = sag ? 0 : NEVER;
        expect(ask() == 0, "an empty socket gives no answer");
        expect_left_high("the wire is high after no answer");
        expect(w.now < 400 * BIT, "it does not wait long for a driver that is not there");
    }
    for (i = 0; i < 8; i++) {
        plug_in();
        w.bad_stop = i;
        expect(ask() == 0, "a damaged answer is refused");
        expect_left_high("the chip waits for a damaged answer to end");
    }
    plug_in();
    w.reply[4] ^= 0x10u;
    expect(ask() == 0, "an answer with a wrong checksum is refused");
}

int main(void)
{
    test_sending();
    test_answers();
    test_trouble();
    if (failures == 0) {
        printf("emboss_wire_test: ok\n");
    }
    return failures != 0;
}
