#include "emboss_radio.h"

#include <string.h>

/* Page copy: a cell is its dot mask (0..63), and these are above any mask. */
#define OP_NEWLINE 0x80u
#define OP_FORMFEED 0x81u
#define OP_FINISH 0x82u
/* A page takes half a second to send, or two heartbeats. Allow plenty. */
#define PAGE_BEATS 8

static void emit(emboss_radio *radio, uint8_t opcode, const uint8_t *payload, uint8_t len)
{
    uint8_t frame[16];
    size_t n;

    if (radio->tx == NULL) {
        return;
    }
    n = embosser_link_encode(frame, sizeof frame, opcode, payload, len);
    if (n == 0) {
        return;
    }
    radio->tx(radio->user, frame, n);
}

/* before: how many cells and newlines of the page went ahead of this one. */
static void send_op(emboss_radio *radio, uint8_t op, size_t before)
{
    uint8_t count[2];

    count[0] = (uint8_t)before;
    count[1] = (uint8_t)(before >> 8);
    switch (op) {
    case OP_NEWLINE:
        emit(radio, EMBOSS_LINK_OP_NEWLINE, NULL, 0);
        break;
    case OP_FORMFEED:
        emit(radio, EMBOSS_LINK_OP_FORMFEED, count, 2);
        break;
    case OP_FINISH:
        emit(radio, EMBOSS_LINK_OP_FINISH, count, 2);
        break;
    default:
        emit(radio, EMBOSS_LINK_OP_CELL, &op, 1);
        break;
    }
}

static void put(emboss_radio *radio, uint8_t op)
{
    if (radio->waiting) {
        if (radio->carry_len < sizeof radio->carry) {
            radio->carry[radio->carry_len++] = op;
        }
        return;
    }
    if (radio->page_len >= sizeof radio->page) {
        return;
    }
    radio->page[radio->page_len++] = op;
    send_op(radio, op, radio->page_len - 1);
    if (op == OP_FORMFEED || op == OP_FINISH) {
        radio->waiting = 1;
        radio->beats = 0;
    }
}

static void on_cell(void *user, uint8_t mask)
{
    put(user, mask);
}

static void on_newline(void *user)
{
    put(user, OP_NEWLINE);
}

static void on_form_feed(void *user)
{
    put(user, OP_FORMFEED);
}

static void finish_if_wanted(emboss_radio *radio)
{
    if (!radio->finish_wanted || radio->waiting) {
        return;
    }
    radio->finish_wanted = 0;
    if (radio->page_len > 0) {
        put(radio, OP_FINISH);
    }
}

static void reset_job(emboss_radio *radio)
{
    emboss_job_reset(&radio->job);
    radio->page_len = 0;
    radio->carry_len = 0;
    radio->waiting = 0;
    radio->finish_wanted = 0;
    radio->repeat_wanted = 0;
}

void emboss_radio_init(emboss_radio *radio, void (*tx)(void *user, const uint8_t *frame, size_t len),
                       void *user)
{
    emboss_job_cbs cbs;

    memset(radio, 0, sizeof *radio);
    radio->tx = tx;
    radio->user = user;
    memset(&cbs, 0, sizeof cbs);
    cbs.user = radio;
    cbs.cell = on_cell;
    cbs.newline = on_newline;
    cbs.form_feed = on_form_feed;
    emboss_job_init(&radio->job, &cbs);
}

void emboss_radio_heartbeat(emboss_radio *radio)
{
    size_t i;

    emit(radio, EMBOSS_LINK_OP_HEARTBEAT, NULL, 0);
    radio->beating = 1;
    radio->beats++;
    if (radio->faulted || !radio->repeat_wanted) {
        return;
    }
    radio->repeat_wanted = 0;
    radio->beats = 0;
    for (i = 0; i < radio->page_len; i++) {
        send_op(radio, radio->page[i], i);
    }
    finish_if_wanted(radio);
}

size_t emboss_radio_feed(emboss_radio *radio, const uint8_t *data, size_t len)
{
    size_t i;

    if (data == NULL) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (!radio->beating || radio->waiting || radio->faulted || radio->repeat_wanted) {
            break;
        }
        emboss_job_feed(&radio->job, data + i, 1);
    }
    return i;
}

void emboss_radio_finish(emboss_radio *radio)
{
    emboss_job_finish(&radio->job);
    emboss_job_reset(&radio->job);
    radio->finish_wanted = 1;
    if (radio->faulted || radio->repeat_wanted) {
        return; /* sent with the repeat of the page */
    }
    finish_if_wanted(radio);
}

static void page_done(emboss_radio *radio)
{
    uint8_t next[EMBOSS_RADIO_CARRY_OPS];
    size_t n = radio->carry_len;
    size_t i;

    if (!radio->waiting) {
        return;
    }
    radio->pages_done++;
    memcpy(next, radio->carry, n);
    radio->carry_len = 0;
    radio->page_len = 0;
    radio->waiting = 0;
    for (i = 0; i < n; i++) {
        put(radio, next[i]);
    }
    finish_if_wanted(radio);
}

void emboss_radio_on_status(emboss_radio *radio, braillatron_job_state state,
                            braillatron_fault_reason fault)
{
    (void)fault;
    if (state == BRAILLATRON_JOB_FAULT) {
        radio->faulted = 1;
        radio->repeat_wanted = 0;
        return;
    }
    if (radio->faulted && state == BRAILLATRON_JOB_IDLE) {
        radio->faulted = 0;
        radio->repeat_wanted = 1;
        return;
    }
    if (state == BRAILLATRON_JOB_DONE) {
        radio->spider_done++;
        page_done(radio);
    }
}

void emboss_radio_on_report(emboss_radio *radio, const uint8_t *payload, uint8_t len)
{
    int missed;

    if (payload == NULL || len < EMBOSS_REPORT_BYTES) {
        return;
    }
    missed = radio->spider_done_known && radio->spider_done != payload[3];
    radio->spider_done = payload[3];
    radio->spider_done_known = 1;
    if (payload[0] == BRAILLATRON_JOB_FAULT) {
        if (!radio->faulted) {
            emboss_radio_on_status(radio, BRAILLATRON_JOB_FAULT,
                                   (braillatron_fault_reason)payload[1]);
        }
        return;
    }
    if (radio->faulted) {
        emboss_radio_on_status(radio, BRAILLATRON_JOB_IDLE, BRAILLATRON_PRINT_FAULT_NONE);
        return;
    }
    if (missed) {
        page_done(radio);
        return;
    }
    if (radio->waiting && radio->beats >= PAGE_BEATS && (payload[4] | payload[5]) != 0) {
        radio->beats = 0;
        send_op(radio, radio->page[radio->page_len - 1], radio->page_len - 1);
    }
}

int emboss_radio_busy(const emboss_radio *radio)
{
    return radio->waiting || radio->page_len > 0 || radio->finish_wanted;
}

void emboss_radio_resume(emboss_radio *radio)
{
    emit(radio, EMBOSS_LINK_OP_CLEAR_FAULT, NULL, 0);
}

void emboss_radio_forget(emboss_radio *radio)
{
    reset_job(radio);
}

void emboss_radio_cancel(emboss_radio *radio)
{
    reset_job(radio);
    emit(radio, EMBOSS_LINK_OP_CANCEL, NULL, 0);
}

int emboss_radio_paper(emboss_radio *radio)
{
    if (!radio->beating || radio->waiting || radio->faulted || radio->repeat_wanted ||
        radio->page_len > 0) {
        return 0;
    }
    put(radio, OP_FORMFEED);
    return 1;
}
