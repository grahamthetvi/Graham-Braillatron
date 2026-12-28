#include "emboss_station.h"

#include <string.h>

#define DEBOUNCE_MS 30u
#define HOLD_MS 2000u
#define BEAT_MS 250u
#define DEAF_MS 1500u        /* no answer for this long: the Spider is gone */
#define RELAY_MS 300u        /* Go pulls the relay in within this */
#define CLEAR_MS 2000u       /* the drivers take about half a second to set up */
#define RESEND_MS 200u
#define REPEAT_MS 5000u
#define GAP_MS 300u          /* silence that keeps two patterns apart */
#define AFTER_WARNING_MS 100u
#define TEST_GO_MS 500u      /* Go was let go this recently, so it brought the power back */

/* On, off, on, ... in milliseconds. */
typedef struct pattern_parts {
    uint16_t ms[5];
    uint8_t count;
} pattern_parts;

static const pattern_parts patterns[] = {
    [EMBOSS_PATTERN_NONE] = {{0}, 0},
    [EMBOSS_PATTERN_MOVING] = {{1100}, 1},
    [EMBOSS_PATTERN_STOPPED] = {{200}, 1},
    [EMBOSS_PATTERN_PAPER] = {{200, 250, 200}, 3},
    [EMBOSS_PATTERN_FAULT] = {{700, 300, 700}, 3},
    [EMBOSS_PATTERN_PAGE] = {{200, 250, 200, 250, 200}, 5},
    [EMBOSS_PATTERN_WELL] = {{200, 250, 700}, 3},
#if EMBOSSER_VERSION >= 3
    [EMBOSS_PATTERN_LIFT_HOOD] = {{700, 300, 200}, 3},
    [EMBOSS_PATTERN_PRESS_STOP] = {{700, 300, 200, 250, 200}, 5},
#endif
};

static uint64_t now_ms(const emboss_station *station)
{
    return station->hal.now_ms(station->hal.user);
}

/* ----------------------------------------------------------------- pulses */

static void sound(emboss_station *station, int on)
{
    station->sounding = on;
    station->hal.signal(station->hal.user, on);
}

/* Starts now, or after a short silence if something was sounding. Returns when. */
static uint64_t play(emboss_station *station, emboss_pattern pattern)
{
    uint64_t now = now_ms(station);
    uint64_t start = now;

    if (station->playing != EMBOSS_PATTERN_NONE) {
        start = now + GAP_MS;
    }
    sound(station, 0);
    station->playing = pattern;
    station->part = 0;
    station->part_until = start;
    return start;
}

static void run_pulses(emboss_station *station)
{
    const pattern_parts *parts = &patterns[station->playing];

    if (station->playing == EMBOSS_PATTERN_NONE || now_ms(station) < station->part_until) {
        return;
    }
    if (station->part >= parts->count) {
        sound(station, 0);
        station->playing = EMBOSS_PATTERN_NONE;
        return;
    }
    sound(station, station->part % 2 == 0);
    station->part_until = now_ms(station) + parts->ms[station->part];
    station->part++;
}

static int alive(const emboss_station *station)
{
    return now_ms(station) - (station->heard ? station->heard_at : station->started_at) < DEAF_MS;
}

static emboss_pattern condition(const emboss_station *station)
{
    if (!alive(station)) {
        return EMBOSS_PATTERN_FAULT;
    }
#if EMBOSSER_VERSION >= 3
    if (station->test == EMBOSS_TEST_FAILED) {
        return EMBOSS_PATTERN_FAULT;
    }
    if (!station->radio.faulted && station->test != EMBOSS_TEST_PASSED) {
        return station->test == EMBOSS_TEST_HOOD ? EMBOSS_PATTERN_LIFT_HOOD
                                                 : EMBOSS_PATTERN_PRESS_STOP;
    }
#endif
    if (!station->radio.faulted) {
        return EMBOSS_PATTERN_NONE;
    }
    switch (station->fault) {
    case BRAILLATRON_PRINT_FAULT_SAFETY:
        return EMBOSS_PATTERN_STOPPED;
    case BRAILLATRON_PRINT_FAULT_PAPER:
        return EMBOSS_PATTERN_PAPER;
    default:
        return EMBOSS_PATTERN_FAULT;
    }
}

/* What a button says when there is nothing else for it to do. */
static void answer(emboss_station *station)
{
    emboss_pattern is = condition(station);

    if (is == EMBOSS_PATTERN_NONE) {
        is = EMBOSS_PATTERN_WELL;
    }
    station->repeat_at = play(station, is) + REPEAT_MS;
}

static void run_condition(emboss_station *station)
{
    emboss_pattern is = condition(station);

    if (is != station->condition) {
        station->condition = is;
        station->repeat_at = 0;
    }
    if (is == EMBOSS_PATTERN_NONE || now_ms(station) < station->repeat_at) {
        return;
    }
    /* Go has its own answer coming. A 'stopped' just before it would confuse. */
    if (station->judging || station->clearing ||
        (station->button[EMBOSS_BUTTON_GO].down && !station->button[EMBOSS_BUTTON_GO].held)) {
        return;
    }
    station->repeat_at = play(station, is) + REPEAT_MS;
}

/* ------------------------------------------------------------------- link */

static void send_frame(void *user, const uint8_t *frame, size_t len)
{
    emboss_station *station = user;

    station->hal.link_write(station->hal.user, frame, len);
}

#if EMBOSSER_VERSION >= 3
/* The daily test watches the motors' power go, and makes sure that only Go brings it back. */
static void watch_test(emboss_station *station, uint8_t before, uint8_t after)
{
    const emboss_button_state *go = &station->button[EMBOSS_BUTTON_GO];

    if ((after & EMBOSS_REPORT_POWER) == 0) {
        if (station->test_ready && station->test < EMBOSS_TEST_PASSED) {
            station->test = station->test == EMBOSS_TEST_HOOD ? EMBOSS_TEST_STOP
                                                              : EMBOSS_TEST_PASSED;
            station->test_waiting = 1;
        }
        station->test_ready = 0;
        return;
    }
    if (station->test_waiting && (before & EMBOSS_REPORT_POWER) == 0) {
        station->test_waiting = 0;
        if (!go->raw && now_ms(station) - go->raw_since > TEST_GO_MS) {
            station->test = EMBOSS_TEST_FAILED;
        }
    }
    if ((after & EMBOSS_REPORT_READY) != 0 && !station->radio.faulted) {
        station->test_ready = 1;
    }
}
#endif

static void on_report(emboss_station *station, const uint8_t *payload, uint8_t len)
{
    if (len < EMBOSS_REPORT_BYTES) {
        return;
    }
    if ((payload[2] & EMBOSS_REPORT_POWER) != 0 && (station->power & EMBOSS_REPORT_POWER) == 0) {
        station->power_at = now_ms(station);
    }
#if EMBOSSER_VERSION >= 3
    watch_test(station, station->power, payload[2]);
#endif
    station->power = payload[2];
    if (payload[0] == BRAILLATRON_JOB_FAULT) {
        station->fault = (braillatron_fault_reason)payload[1];
    }
    station->spider_quiet =
        (payload[2] & EMBOSS_REPORT_BUSY) == 0 && (payload[4] | payload[5]) == 0 &&
        (payload[0] == BRAILLATRON_JOB_IDLE || payload[0] == BRAILLATRON_JOB_DONE);
    station->heard = 1;
    station->heard_at = now_ms(station);
    emboss_radio_on_report(&station->radio, payload, len);
}

static void read_link(emboss_station *station)
{
    uint8_t data[64];
    size_t n;
    size_t i;

    while ((n = station->hal.link_read(station->hal.user, data, sizeof data)) > 0) {
        for (i = 0; i < n; i++) {
            uint8_t opcode = 0;
            uint8_t payload[EMBOSS_LINK_MAX_PAYLOAD] = {0};
            uint8_t len = 0;

            if (!embosser_link_parser_feed(&station->parser, data[i], &opcode, payload, &len)) {
                continue;
            }
            if (opcode == EMBOSS_LINK_OP_REPORT) {
                on_report(station, payload, len);
            } else if (opcode == EMBOSS_LINK_OP_STATUS && len == 2) {
                if (payload[0] == BRAILLATRON_JOB_FAULT) {
                    station->fault = (braillatron_fault_reason)payload[1];
                }
                emboss_radio_on_status(&station->radio, (braillatron_job_state)payload[0],
                                       (braillatron_fault_reason)payload[1]);
            }
        }
    }
}

/*
 * If the Spider has gone quiet, the heartbeats slow down on purpose. If it can
 * still hear us, it then stops the motors, because nobody can tell what it does.
 */
static void beat(emboss_station *station)
{
    uint64_t now = now_ms(station);

    if (now < station->beat_at) {
        return;
    }
    station->beat_at =
        now + (alive(station) ? BEAT_MS : EMBOSS_LINK_HEARTBEAT_MS + EMBOSS_LINK_HEARTBEAT_MS / 2);
    emboss_radio_heartbeat(&station->radio);
}

/* ---------------------------------------------------------------- the job */

static int in_job(const emboss_station *station)
{
    return station->job != EMBOSS_JOB_NONE || emboss_radio_busy(&station->radio);
}

static void end_job(emboss_station *station)
{
    station->job = EMBOSS_JOB_NONE;
    station->sending = 0;
    station->warned = 0;
}

static void begin_job(emboss_station *station, emboss_job_kind job, uint32_t length)
{
    station->job = job;
    station->length = length;
    station->offset = 0;
    station->sending = 0;
    station->warned = 0;
    station->finished = 0;
}

static size_t read_job(emboss_station *station, uint8_t *data, size_t len)
{
    size_t left = station->length - station->offset;

    if (len > left) {
        len = left;
    }
    if (station->job == EMBOSS_JOB_STATUS_PAGE) {
        memcpy(data, station->page + station->offset, len);
        return len;
    }
    return station->hal.file_read(station->hal.user, station->offset, data, len);
}

static void send_job(emboss_station *station)
{
    uint8_t data[64];

    while (station->offset < station->length) {
        size_t n = read_job(station, data, sizeof data);
        size_t taken = emboss_radio_feed(&station->radio, data, n);

        station->offset += (uint32_t)taken;
        if (n == 0 || taken < n) {
            return; /* a page is being embossed: offer the rest later */
        }
    }
    emboss_radio_finish(&station->radio);
    station->sending = 0;
}

static void run_job(emboss_station *station)
{
    if (station->pages_seen != station->radio.pages_done) {
        station->pages_seen = station->radio.pages_done;
        (void)play(station, EMBOSS_PATTERN_PAGE);
    }
    if (station->job == EMBOSS_JOB_NONE || station->job == EMBOSS_JOB_RECEIVING) {
        return;
    }
    if (station->sending) {
        send_job(station);
        return;
    }
    if (station->warned && station->go_at == 0) { /* all of it has been sent */
        if (!emboss_radio_busy(&station->radio) && !station->radio.faulted) {
            end_job(station);
            station->finished = 1;
        }
        return;
    }
#if EMBOSSER_VERSION >= 3
    if (station->test != EMBOSS_TEST_PASSED) {
        station->warned = 0;
        return; /* the job waits for the daily test */
    }
#endif
    if (station->radio.faulted || !alive(station) || station->cancelling) {
        station->warned = 0; /* warn again after Go */
        return;
    }
    if (!station->warned) {
        station->warned = 1;
        station->go_at = play(station, EMBOSS_PATTERN_MOVING) +
                         patterns[EMBOSS_PATTERN_MOVING].ms[0] + AFTER_WARNING_MS;
        return;
    }
    if (now_ms(station) < station->go_at) {
        return;
    }
    if (station->job == EMBOSS_JOB_PAPER) {
        if (emboss_radio_paper(&station->radio)) {
            station->go_at = 0;
        }
        return;
    }
    station->go_at = 0;
    station->sending = 1;
}

/* ------------------------------------------------------------ status page */

/* One symbol of UEB in braille ASCII, or NULL. Letters and digits are not here. */
static const char *symbol(char c)
{
    static const struct {
        char c;
        const char *braille;
    } symbols[] = {{'.', "4"},  {',', "1"},   {':', "3"},    {'-', "-"},    {'\'', "'"},
                   {'!', "6"},  {'?', "8"},   {'_', ".-"},   {'/', "_/"},   {'@', "@a"},
                   {'&', "@&"}, {'#', "_?"},  {'+', "\"6"},  {'(', "\"<"},  {')', "\">"},
                   {'$', "@s"}, {'*', "\"9"}, {'=', "\"7"},  {';', "2"}};
    size_t i;

    for (i = 0; i < sizeof symbols / sizeof symbols[0]; i++) {
        if (symbols[i].c == c) {
            return symbols[i].braille;
        }
    }
    return NULL;
}

size_t emboss_braille(char *dst, size_t dst_len, const char *text)
{
    size_t used = 0;
    int number = 0;

    if (dst_len == 0) {
        return 0;
    }
    for (; *text != '\0'; text++) {
        char out[4] = {0};
        char c = *text;

        if (c >= '0' && c <= '9') {
            size_t n = 0;

            if (!number) {
                out[n++] = '#';
            }
            out[n] = c == '0' ? 'J' : (char)('A' + (c - '1'));
            number = 1;
        } else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            size_t n = 0;

            if (c >= 'a') {
                if (number && c <= 'j') {
                    out[n++] = ';'; /* or it would read as a digit */
                }
                c = (char)(c - 'a' + 'A');
            } else {
                out[n++] = ',';
            }
            out[n] = c;
            number = 0;
        } else if (c == ' ' || c == '\n') {
            out[0] = c;
            number = 0;
        } else {
            const char *found = symbol(c);

            strcpy(out, found != NULL ? found : "8"); /* a question mark */
            number = number && (c == '.' || c == ',');
        }
        if (used + strlen(out) + 1 > dst_len) {
            break;
        }
        strcpy(dst + used, out);
        used += strlen(out);
    }
    dst[used] = '\0';
    return used;
}

static void add(char *text, size_t len, const char *more)
{
    size_t used = strlen(text);

    if (used + strlen(more) < len) {
        strcpy(text + used, more);
    }
}

/* Only made while the machine is well, so paper and faults are always good news. */
static uint32_t make_status_page(emboss_station *station)
{
    char text[256] = "Braillatron embosser\nVersion " EMBOSS_VERSION "\nMotor board connected\n";
    char name[33] = "";
    char address[46] = "";
    size_t used;

    station->hal.network(station->hal.user, name, sizeof name, address, sizeof address);
    name[sizeof name - 1] = '\0';
    address[sizeof address - 1] = '\0';
    if (name[0] == '\0') {
        add(text, sizeof text, "No network is set\n");
    } else {
        add(text, sizeof text, "Network ");
        add(text, sizeof text, name);
        add(text, sizeof text, address[0] == '\0' ? "\nNot connected to it\n" : "\nAddress ");
        if (address[0] != '\0') {
            add(text, sizeof text, address);
            add(text, sizeof text, "\n");
        }
    }
    add(text, sizeof text, "Paper loaded\nNo faults\n");
    used = emboss_braille(station->page, sizeof station->page, text);
    if (used + EMBOSSER_LINE_CELLS < sizeof station->page) {
        memset(station->page + used, '=', EMBOSSER_LINE_CELLS);
        used += EMBOSSER_LINE_CELLS;
    }
    return (uint32_t)used;
}

/* ---------------------------------------------------------------- buttons */

/*
 * Did this press of Go start the motor supply, or find it already on? If the
 * supply came on later, Stop was released while Go was held down.
 */
static int go_counts(const emboss_station *station, uint64_t pressed)
{
    return alive(station) && (station->power & EMBOSS_REPORT_POWER) != 0 &&
           station->power_at <= pressed + RELAY_MS;
}

static void judge_go(emboss_station *station)
{
    uint64_t now = now_ms(station);
    const emboss_button_state *go = &station->button[EMBOSS_BUTTON_GO];

    if (station->judging && now >= station->judge_at) {
        station->judging = 0;
        if (!station->radio.faulted) {
            answer(station);
        } else if (go_counts(station, go->down_at)) {
            station->clearing = 1;
            station->clear_until = now + CLEAR_MS;
            station->send_at = now;
        } else {
            answer(station);
        }
    }
    if (!station->clearing) {
        return;
    }
    if (!station->radio.faulted) {
        station->clearing = 0;
        if (station->judge_cancel || !in_job(station)) {
            answer(station);
        } else if (emboss_radio_busy(&station->radio) || station->sending) {
            /* The Spider waits 1.2 s from the first message. Send none until the pulse starts. */
            station->beat_at = play(station, EMBOSS_PATTERN_MOVING) + BEAT_MS;
        } /* else the job has not begun, and gives its own warning */
        return;
    }
    if (now >= station->clear_until || !go_counts(station, go->down_at)) {
        station->clearing = 0;
        answer(station);
        return;
    }
    if (now >= station->send_at) {
        station->send_at = now + RESEND_MS;
        if (station->judge_cancel) {
            emboss_radio_cancel(&station->radio);
        } else {
            emboss_radio_resume(&station->radio);
        }
    }
}

/* A cancel that got lost would let the Spider print on. Repeat it until it is quiet. */
static void run_cancel(emboss_station *station)
{
    if (!station->cancelling) {
        return;
    }
    if (station->radio.faulted) {
        station->cancelling = 0;
        return;
    }
    if (station->spider_quiet) {
        station->cancelling = 0;
        answer(station);
        return;
    }
    if (now_ms(station) >= station->send_at) {
        station->send_at = now_ms(station) + 2 * BEAT_MS;
        emboss_radio_cancel(&station->radio);
    }
}

static void cancel(emboss_station *station, const emboss_button_state *go)
{
    int had_job = in_job(station);

    end_job(station);
    emboss_radio_forget(&station->radio);
    station->finished = 0;
    station->clearing = 0;
    station->judging = 0;
    if (!station->radio.faulted) {
        if (!had_job) {
            answer(station);
            return;
        }
        station->cancelling = 1;
        station->spider_quiet = 0; /* wait for a report from after the cancel */
        station->send_at = now_ms(station);
        return;
    }
    if (go->stopped_first && go_counts(station, go->down_at)) {
        station->judge_cancel = 1;
        station->clearing = 1;
        station->clear_until = now_ms(station) + CLEAR_MS;
        station->send_at = now_ms(station);
        return;
    }
    answer(station);
}

static void pressed(emboss_station *station, emboss_button which)
{
    emboss_button_state *button = &station->button[which];

    button->stopped_first = station->radio.faulted;
    if (which != EMBOSS_BUTTON_PAPER) {
        return;
    }
    if (condition(station) != EMBOSS_PATTERN_NONE || in_job(station) || station->cancelling) {
        answer(station);
        return;
    }
    begin_job(station, EMBOSS_JOB_PAPER, 0);
}

static void held(emboss_station *station, emboss_button which)
{
    if (which == EMBOSS_BUTTON_GO) {
        cancel(station, &station->button[which]);
        return;
    }
    if (which != EMBOSS_BUTTON_INFO) {
        return;
    }
    if (condition(station) != EMBOSS_PATTERN_NONE || in_job(station) || station->cancelling) {
        answer(station);
        return;
    }
    begin_job(station, EMBOSS_JOB_STATUS_PAGE, make_status_page(station));
}

static void released(emboss_station *station, emboss_button which)
{
    const emboss_button_state *button = &station->button[which];
    uint64_t now = now_ms(station);

    if (which == EMBOSS_BUTTON_INFO) {
        answer(station);
    }
    if (which != EMBOSS_BUTTON_GO) {
        return;
    }
    if (!button->stopped_first || station->clearing) {
        answer(station);
        return;
    }
    station->judging = 1;
    station->judge_cancel = 0;
    station->judge_at = button->down_at + RELAY_MS > now ? button->down_at + RELAY_MS : now;
}

static void read_buttons(emboss_station *station)
{
    uint64_t now = now_ms(station);
    int i;

    for (i = 0; i < (int)EMBOSS_BUTTONS; i++) {
        emboss_button_state *button = &station->button[i];
        int raw = station->hal.button(station->hal.user, (emboss_button)i) != 0;

        if (raw != button->raw) {
            button->raw = raw;
            button->raw_since = now;
        }
        if (raw != button->down && now - button->raw_since >= DEBOUNCE_MS) {
            button->down = raw;
            if (raw) {
                button->down_at = button->raw_since;
                button->held = 0;
                pressed(station, (emboss_button)i);
            } else if (!button->held) {
                released(station, (emboss_button)i);
            }
        }
        if (button->down && !button->held && now - button->down_at >= HOLD_MS) {
            button->held = 1;
            held(station, (emboss_button)i);
        }
    }
}

/* ----------------------------------------------------------------- public */

void emboss_station_init(emboss_station *station, const emboss_station_hal *hal)
{
    int i;

    memset(station, 0, sizeof *station);
    station->hal = *hal;
    embosser_link_parser_init(&station->parser);
    emboss_radio_init(&station->radio, send_frame, station);
    /* Until the Spider says otherwise, the machine is stopped. */
    station->radio.faulted = 1;
    station->fault = BRAILLATRON_PRINT_FAULT_SAFETY;
    station->started_at = now_ms(station);
    sound(station, 0);
    for (i = 0; i < (int)EMBOSS_BUTTONS; i++) {
        /* A button that is down at switch-on does nothing until it is let go. */
        station->button[i].raw = hal->button(hal->user, (emboss_button)i) != 0;
        station->button[i].down = station->button[i].raw;
        station->button[i].held = 1;
    }
}

void emboss_station_run(emboss_station *station)
{
    read_link(station);
    read_buttons(station);
    judge_go(station);
    run_cancel(station);
    beat(station);
    run_job(station);
    run_condition(station);
    run_pulses(station);
}

int emboss_station_free(const emboss_station *station)
{
    return !in_job(station) && !station->cancelling;
}

int emboss_station_receive(emboss_station *station)
{
    if (!emboss_station_free(station)) {
        return 0;
    }
    begin_job(station, EMBOSS_JOB_RECEIVING, 0);
    return 1;
}

int emboss_station_received(emboss_station *station, uint32_t length)
{
    if (station->job != EMBOSS_JOB_RECEIVING) {
        return 0;
    }
    if (length == 0) {
        end_job(station);
        return 1;
    }
    begin_job(station, EMBOSS_JOB_FILE, length);
    return 1;
}

braillatron_job_state emboss_station_state(const emboss_station *station,
                                           braillatron_fault_reason *fault)
{
    *fault = BRAILLATRON_PRINT_FAULT_NONE;
    if (!alive(station)) {
        *fault = BRAILLATRON_PRINT_FAULT_MOTION;
        return BRAILLATRON_JOB_FAULT;
    }
#if EMBOSSER_VERSION >= 3
    if (station->test == EMBOSS_TEST_FAILED) {
        *fault = BRAILLATRON_PRINT_FAULT_SAFETY;
        return BRAILLATRON_JOB_FAULT;
    }
#endif
    if (station->radio.faulted) {
        *fault = station->fault;
        return BRAILLATRON_JOB_FAULT;
    }
    if (station->job == EMBOSS_JOB_RECEIVING) {
        return BRAILLATRON_JOB_RECEIVING;
    }
    if (station->job != EMBOSS_JOB_NONE && !station->sending &&
        !(station->warned && station->go_at == 0)) {
        return BRAILLATRON_JOB_QUEUED;
    }
    if (in_job(station)) {
        return BRAILLATRON_JOB_PRINTING;
    }
    return station->finished ? BRAILLATRON_JOB_DONE : BRAILLATRON_JOB_IDLE;
}

const char *emboss_station_words(const emboss_station *station)
{
    braillatron_fault_reason fault;

    if (!alive(station)) {
        return "Fault. The motor board is not answering. Check the wires between the two boards.";
    }
#if EMBOSSER_VERSION >= 3
    if (station->test == EMBOSS_TEST_FAILED) {
        return "Do not use the embosser. The motors got their power back before anyone pressed "
               "Go. Unplug it and have the safety wiring checked.";
    }
    if (!station->radio.faulted && station->test == EMBOSS_TEST_HOOD) {
        return "Safety test, part 1 of 2. Lift the hood. The motors should lose their power. "
               "Then shut the hood and press Go on the embosser.";
    }
    if (!station->radio.faulted && station->test == EMBOSS_TEST_STOP) {
        return "Safety test, part 2 of 2. Press Stop. The motors should lose their power. "
               "Then release Stop and press Go on the embosser.";
    }
#endif
    switch (emboss_station_state(station, &fault)) {
    case BRAILLATRON_JOB_RECEIVING:
        return "Receiving a file.";
    case BRAILLATRON_JOB_QUEUED:
        return "About to print.";
    case BRAILLATRON_JOB_PRINTING:
        return "Printing.";
    case BRAILLATRON_JOB_DONE:
        return "Ready. The last file is finished.";
    case BRAILLATRON_JOB_FAULT:
        break;
    default:
        return "Ready.";
    }
    switch (fault) {
    case BRAILLATRON_PRINT_FAULT_SAFETY:
#if EMBOSSER_VERSION == 2
        return "Stopped. Release Stop, close the windows and feed covers, then press Go on the "
               "embosser.";
#else
        return "Stopped. Release Stop, shut the hood, then press Go on the embosser.";
#endif
    case BRAILLATRON_PRINT_FAULT_PAPER:
        return "Out of paper. Load paper, then press Go on the embosser.";
    default:
        return "Fault. Something is stuck or a sensor is not working. Check the embosser, then "
               "press Go on it.";
    }
}
