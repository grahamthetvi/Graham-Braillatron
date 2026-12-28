#include "emboss_pipeline.h"

#include <string.h>

/*
 * One stop per cell, one press per stop.
 *
 * Cell n is at carriage X = n x 6000. The right column of cell n is pressed
 * there, together with the left column of cell n - 4, which has just come under
 * wheel A (embosser_head.h has the arithmetic). A newline makes up to eight more
 * stops for the left columns still waiting, then returns the carriage and
 * feeds one line. Stops with nothing to press are skipped.
 *
 * The first line is held only while it still matches the "BRF1 " prefix
 * (a tab after "BRF1" is accepted, as in BrfCableParser).
 */

static void publish_status(emboss_pipeline *pipeline)
{
    if (pipeline->status == NULL || pipeline->status_len == 0) {
        return;
    }
    (void)braillatron_print_status_line(pipeline->status, pipeline->status_len,
                                        pipeline->state, pipeline->fault);
}

static void set_state(emboss_pipeline *pipeline, braillatron_job_state state)
{
    braillatron_fault_reason fault = BRAILLATRON_PRINT_FAULT_NONE;

    if (state == BRAILLATRON_JOB_FAULT) {
        fault = pipeline->fault;
    }
    if (pipeline->state == state && pipeline->fault == fault) {
        return;
    }
    pipeline->state = state;
    pipeline->fault = fault;
    publish_status(pipeline);
}

static int stopped(const emboss_pipeline *pipeline)
{
    return pipeline->state == BRAILLATRON_JOB_FAULT || !pipeline->motors_enabled;
}

static void clear_line(emboss_pipeline *pipeline)
{
    pipeline->cell = 0;
    memset(pipeline->left_wait, 0, sizeof pipeline->left_wait);
}

static void enter_fault(emboss_pipeline *pipeline, braillatron_fault_reason reason)
{
    if (pipeline->page_started) {
        pipeline->page_spoiled = 1;
    }
    pipeline->motors_enabled = 0;
    pipeline->homed = 0;
    clear_line(pipeline);
    if (pipeline->motor.set_enable != NULL) {
        pipeline->motor.set_enable(pipeline->motor.user, 0);
    }
    pipeline->fault = reason;
    pipeline->state = BRAILLATRON_JOB_IDLE;
    set_state(pipeline, BRAILLATRON_JOB_FAULT);
}

static int refuse_if_no_paper(emboss_pipeline *pipeline)
{
    if (!pipeline->paper_known || pipeline->paper_present) {
        return 0;
    }
    enter_fault(pipeline, BRAILLATRON_PRINT_FAULT_PAPER);
    return 1;
}

static void feed_paper(emboss_pipeline *pipeline, int32_t delta_um)
{
    if (delta_um <= 0) {
        return;
    }
    pipeline->page_started = 1;
    if (pipeline->motor.feed_y != NULL) {
        pipeline->motor.feed_y(pipeline->motor.user, delta_um);
    }
    if (stopped(pipeline)) {
        return;
    }
    pipeline->page_y_um += delta_um;
    pipeline->fed_um += delta_um;
}

static void next_page(emboss_pipeline *pipeline)
{
    feed_paper(pipeline, EMBOSSER_PAGE_LENGTH_UM - pipeline->page_y_um);
    if (stopped(pipeline)) {
        return;
    }
    pipeline->page_y_um = 0;
    pipeline->page_line = 0;
    pipeline->page_started = 0;
    pipeline->page_spoiled = 0;
}

/* Paper, then home, then eject a spoiled sheet. Zero if motion may not go on. */
static int ready_to_move(emboss_pipeline *pipeline)
{
    if (stopped(pipeline) || refuse_if_no_paper(pipeline)) {
        return 0;
    }
    if (!pipeline->homed) {
        if (pipeline->motor.home != NULL &&
            !pipeline->motor.home(pipeline->motor.user)) {
            if (!stopped(pipeline)) {
                enter_fault(pipeline, BRAILLATRON_PRINT_FAULT_MOTION);
            }
            return 0;
        }
        if (stopped(pipeline)) {
            return 0;
        }
        pipeline->homed = 1;
        pipeline->x_um = 0;
    }
    if (pipeline->page_spoiled) {
        next_page(pipeline);
    }
    return !stopped(pipeline);
}

static void travel_to(emboss_pipeline *pipeline, int32_t target_x_um)
{
    int32_t delta_um = target_x_um - pipeline->x_um;

    if (delta_um == 0) {
        return;
    }
    if (pipeline->motor.travel_x != NULL) {
        pipeline->motor.travel_x(pipeline->motor.user, delta_um);
    }
    if (stopped(pipeline)) {
        return;
    }
    pipeline->x_um = target_x_um;
}

/* Stop at the current cell: this cell's right column, and the left column that
 * has waited (embosser_head.h). */
static void stop_and_press(emboss_pipeline *pipeline, uint8_t mask)
{
    size_t slot = (size_t)pipeline->cell % EMBOSSER_LEFT_DELAY_CELLS;
    uint8_t left = pipeline->left_wait[slot];
    uint8_t right = EMBOSSER_RIGHT_COLUMN(mask);

    if (left != 0 || right != 0) {
        travel_to(pipeline, pipeline->cell * BRAILLATRON_CELL_PITCH_UM);
        if (stopped(pipeline)) {
            return;
        }
        pipeline->page_started = 1;
        if (pipeline->motor.press != NULL) {
            pipeline->motor.press(pipeline->motor.user, left, right, pipeline->x_um);
        }
        if (stopped(pipeline)) {
            return;
        }
    }
    pipeline->left_wait[slot] = EMBOSSER_LEFT_COLUMN(mask);
    pipeline->cell++;
}

/* Press the left columns still waiting, then return the carriage. */
static void close_line(emboss_pipeline *pipeline)
{
    int i;

    for (i = 0; i < EMBOSSER_LEFT_DELAY_CELLS; i++) {
        stop_and_press(pipeline, 0);
        if (stopped(pipeline)) {
            return;
        }
    }
    clear_line(pipeline);
    travel_to(pipeline, 0);
}

static void newline(emboss_pipeline *pipeline)
{
    if (!ready_to_move(pipeline)) {
        return;
    }
    if (pipeline->page_line >= EMBOSSER_PAGE_LINES) {
        enter_fault(pipeline, BRAILLATRON_PRINT_FAULT_OVERFLOW);
        return;
    }
    close_line(pipeline);
    if (stopped(pipeline)) {
        return;
    }
    feed_paper(pipeline, BRAILLATRON_LINE_ADVANCE_UM);
    if (stopped(pipeline)) {
        return;
    }
    pipeline->page_line++;
    if (pipeline->state == BRAILLATRON_JOB_RECEIVING ||
        pipeline->state == BRAILLATRON_JOB_QUEUED) {
        set_state(pipeline, BRAILLATRON_JOB_PRINTING);
    }
}

static void form_feed(emboss_pipeline *pipeline)
{
    int was_spoiled = pipeline->page_spoiled;

    if (!ready_to_move(pipeline)) {
        return;
    }
    if (was_spoiled) {
        /* Ejecting the spoiled sheet was this form feed. */
        set_state(pipeline, BRAILLATRON_JOB_DONE);
        return;
    }
    close_line(pipeline);
    if (stopped(pipeline)) {
        return;
    }
    next_page(pipeline);
    if (stopped(pipeline)) {
        return;
    }
    set_state(pipeline, BRAILLATRON_JOB_DONE);
}

static void submit_cell(emboss_pipeline *pipeline, uint8_t mask)
{
    if (!ready_to_move(pipeline)) {
        return;
    }
    if (pipeline->cell >= EMBOSSER_LINE_CELLS ||
        pipeline->page_line >= EMBOSSER_PAGE_LINES) {
        enter_fault(pipeline, BRAILLATRON_PRINT_FAULT_OVERFLOW);
        return;
    }
    set_state(pipeline, BRAILLATRON_JOB_PRINTING);
    stop_and_press(pipeline, mask);
}

static int pipeline_is_faulted(void *user)
{
    const emboss_pipeline *pipeline = user;

    return pipeline->state == BRAILLATRON_JOB_FAULT;
}

static void note_new_job(emboss_pipeline *pipeline)
{
    if (pipeline->state != BRAILLATRON_JOB_IDLE &&
        pipeline->state != BRAILLATRON_JOB_DONE) {
        return;
    }
    pipeline->filename[0] = '\0';
    set_state(pipeline, BRAILLATRON_JOB_RECEIVING);
}

static void pipeline_on_cell(void *user, uint8_t mask)
{
    emboss_pipeline *pipeline = user;

    note_new_job(pipeline);
    submit_cell(pipeline, mask);
}

static void pipeline_on_newline(void *user)
{
    emboss_pipeline *pipeline = user;

    note_new_job(pipeline);
    newline(pipeline);
}

static void pipeline_on_form_feed(void *user)
{
    emboss_pipeline *pipeline = user;

    note_new_job(pipeline);
    form_feed(pipeline);
}

static void pipeline_on_filename(void *user, const char *name)
{
    emboss_pipeline *pipeline = user;
    size_t n = 0;

    if (name == NULL) {
        pipeline->filename[0] = '\0';
        return;
    }
    while (name[n] != '\0' && n + 1 < EMBOSS_FILENAME_CAP) {
        pipeline->filename[n] = name[n];
        n++;
    }
    pipeline->filename[n] = '\0';
}

static void pipeline_on_overflow(void *user)
{
    enter_fault(user, BRAILLATRON_PRINT_FAULT_OVERFLOW);
}

static void bind_job(emboss_pipeline *pipeline)
{
    emboss_job_cbs cbs;

    memset(&cbs, 0, sizeof cbs);
    cbs.user = pipeline;
    cbs.cell = pipeline_on_cell;
    cbs.newline = pipeline_on_newline;
    cbs.form_feed = pipeline_on_form_feed;
    cbs.filename = pipeline_on_filename;
    cbs.overflow = pipeline_on_overflow;
    cbs.is_faulted = pipeline_is_faulted;
    emboss_job_init(&pipeline->job, &cbs);
}

static void begin_job_if_idle(emboss_pipeline *pipeline)
{
    if (pipeline->state != BRAILLATRON_JOB_IDLE &&
        pipeline->state != BRAILLATRON_JOB_DONE) {
        return;
    }
    pipeline->filename[0] = '\0';
    set_state(pipeline, BRAILLATRON_JOB_RECEIVING);
}

void emboss_pipeline_init(emboss_pipeline *pipeline, const emboss_motor *motor,
                          char *status, size_t status_len)
{
    memset(pipeline, 0, sizeof *pipeline);
    if (motor != NULL) {
        pipeline->motor = *motor;
    }
    pipeline->status = status;
    pipeline->status_len = status_len;
    pipeline->motors_enabled = 1;
    pipeline->state = BRAILLATRON_JOB_IDLE;
    pipeline->fault = BRAILLATRON_PRINT_FAULT_NONE;
    bind_job(pipeline);
    if (pipeline->motor.set_enable != NULL) {
        pipeline->motor.set_enable(pipeline->motor.user, 1);
    }
    publish_status(pipeline);
}

void emboss_pipeline_set_paper_present(emboss_pipeline *pipeline, int present)
{
    pipeline->paper_known = 1;
    pipeline->paper_present = present ? 1 : 0;
}

void emboss_pipeline_set_armed(emboss_pipeline *pipeline, int armed)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT) {
        pipeline->motors_enabled = 0;
        if (pipeline->motor.set_enable != NULL) {
            pipeline->motor.set_enable(pipeline->motor.user, 0);
        }
        return;
    }
    pipeline->motors_enabled = armed ? 1 : 0;
    if (pipeline->motor.set_enable != NULL) {
        pipeline->motor.set_enable(pipeline->motor.user, armed ? 1 : 0);
    }
}

void emboss_pipeline_cell(emboss_pipeline *pipeline, uint8_t dot_mask)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT || !pipeline->motors_enabled) {
        return;
    }
    begin_job_if_idle(pipeline);
    submit_cell(pipeline, dot_mask);
}

void emboss_pipeline_newline(emboss_pipeline *pipeline)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT || !pipeline->motors_enabled) {
        return;
    }
    begin_job_if_idle(pipeline);
    newline(pipeline);
}

void emboss_pipeline_form_feed(emboss_pipeline *pipeline)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT || !pipeline->motors_enabled) {
        return;
    }
    begin_job_if_idle(pipeline);
    form_feed(pipeline);
}

void emboss_pipeline_feed(emboss_pipeline *pipeline, const uint8_t *data, size_t len)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT || data == NULL || len == 0) {
        return;
    }
    begin_job_if_idle(pipeline);
    emboss_job_feed(&pipeline->job, data, len);
}

void emboss_pipeline_finish(emboss_pipeline *pipeline)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT) {
        return;
    }
    emboss_job_finish(&pipeline->job);
    if (pipeline->cell > 0 || pipeline->page_started) {
        form_feed(pipeline);
    }
    if (stopped(pipeline)) {
        return;
    }
    if (pipeline->state == BRAILLATRON_JOB_RECEIVING ||
        pipeline->state == BRAILLATRON_JOB_PRINTING ||
        pipeline->state == BRAILLATRON_JOB_QUEUED) {
        set_state(pipeline, BRAILLATRON_JOB_DONE);
    }
    emboss_job_reset(&pipeline->job);
}

void emboss_pipeline_safety_cut(emboss_pipeline *pipeline)
{
    enter_fault(pipeline, BRAILLATRON_PRINT_FAULT_SAFETY);
}

void emboss_pipeline_fault(emboss_pipeline *pipeline, braillatron_fault_reason reason)
{
    if (reason == BRAILLATRON_PRINT_FAULT_NONE) {
        reason = BRAILLATRON_PRINT_FAULT_MOTION;
    }
    enter_fault(pipeline, reason);
}

static void leave_fault(emboss_pipeline *pipeline, int enable_motors)
{
    if (pipeline->state != BRAILLATRON_JOB_FAULT) {
        return;
    }
    if (pipeline->fault == BRAILLATRON_PRINT_FAULT_PAPER) {
        pipeline->page_y_um = 0;
        pipeline->page_line = 0;
        pipeline->page_started = 0;
        pipeline->page_spoiled = 0;
    }
    emboss_job_reset(&pipeline->job);
    pipeline->motors_enabled = enable_motors ? 1 : 0;
    if (pipeline->motor.set_enable != NULL) {
        pipeline->motor.set_enable(pipeline->motor.user, enable_motors ? 1 : 0);
    }
    pipeline->fault = BRAILLATRON_PRINT_FAULT_NONE;
    pipeline->state = BRAILLATRON_JOB_FAULT;
    set_state(pipeline, BRAILLATRON_JOB_IDLE);
}

void emboss_pipeline_clear_fault(emboss_pipeline *pipeline)
{
    leave_fault(pipeline, 1);
}

void emboss_pipeline_clear_fault_held(emboss_pipeline *pipeline)
{
    leave_fault(pipeline, 0);
}

void emboss_pipeline_cancel(emboss_pipeline *pipeline)
{
    if (pipeline->state == BRAILLATRON_JOB_FAULT) {
        leave_fault(pipeline, 0);
        return;
    }
    if (pipeline->page_started) {
        pipeline->page_spoiled = 1;
    }
    clear_line(pipeline);
    emboss_job_reset(&pipeline->job);
    set_state(pipeline, BRAILLATRON_JOB_IDLE);
}

int32_t emboss_pipeline_x_um(const emboss_pipeline *pipeline)
{
    return pipeline->x_um;
}

int32_t emboss_pipeline_page_y_um(const emboss_pipeline *pipeline)
{
    return pipeline->page_y_um;
}

int32_t emboss_pipeline_page_line(const emboss_pipeline *pipeline)
{
    return pipeline->page_line;
}

int64_t emboss_pipeline_fed_um(const emboss_pipeline *pipeline)
{
    return pipeline->fed_um;
}

braillatron_job_state emboss_pipeline_state(const emboss_pipeline *pipeline)
{
    return pipeline->state;
}

int emboss_pipeline_motors_enabled(const emboss_pipeline *pipeline)
{
    return pipeline->motors_enabled;
}

const char *emboss_pipeline_filename(const emboss_pipeline *pipeline)
{
    return pipeline->filename;
}
