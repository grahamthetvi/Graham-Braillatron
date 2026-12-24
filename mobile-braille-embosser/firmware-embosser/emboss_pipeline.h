/*
 * Host-testable embosser pipeline for the twin-wheel head. No stepper board,
 * no Arduino, no ESP-IDF. Motor pulses are a struct of function pointers until
 * a driver board exists. Geometry is in embosser_head.h.
 */

#ifndef EMBOSS_PIPELINE_H
#define EMBOSS_PIPELINE_H

#include "emboss_job.h"
#include "embosser_head.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * press turns wheel A to pattern left (dots 1, 2, 3) and wheel B to pattern
 * right (dots 4, 5, 6), then gives one full turn of the press. A pattern is
 * 0..7 and 0 is the blank side. x_um is the absolute carriage position.
 * travel_x delta is micrometres; positive moves +X, away from home.
 * feed_y delta is micrometres; positive feeds paper forward.
 * set_enable: nonzero allows the motors to run.
 * home lowers the press, THEN zeroes both wheels, THEN returns the carriage to
 * X = 0. That order matters: the pins may still be through the paper. It
 * returns nonzero when every sensor was found. A NULL home counts as found, so
 * only a test may leave it NULL. NULL is allowed for the others too.
 */
typedef struct emboss_motor {
    void *user;
    void (*press)(void *user, uint8_t left, uint8_t right, int32_t x_um);
    void (*travel_x)(void *user, int32_t delta_um);
    void (*feed_y)(void *user, int32_t delta_um);
    void (*set_enable)(void *user, int enabled);
    int (*home)(void *user);
} emboss_motor;

typedef struct emboss_pipeline {
    emboss_motor motor;
    char *status;
    size_t status_len;
    braillatron_job_state state;
    braillatron_fault_reason fault;
    int motors_enabled;
    int paper_known;
    int paper_present;
    int homed;        /* zero after power-up and after every fault */
    int page_started; /* paper has moved or been marked since the page top */
    int page_spoiled; /* a fault interrupted this sheet; eject it, don't add to it */
    int32_t x_um;
    int32_t page_y_um;
    int32_t page_line;
    int64_t fed_um;
    int cell; /* cells submitted on this line */
    uint8_t left_wait[EMBOSSER_LEFT_DELAY_CELLS];
    emboss_job job;
    char filename[EMBOSS_FILENAME_CAP];
} emboss_pipeline;

void emboss_pipeline_init(emboss_pipeline *pipeline, const emboss_motor *motor,
                          char *status, size_t status_len);

/* Stream BRF bytes. Does not store the document. */
void emboss_pipeline_feed(emboss_pipeline *pipeline, const uint8_t *data, size_t len);

/*
 * Commands from the Spider side of the link. BRF parsing and line fitting have
 * already happened. A cell past EMBOSSER_LINE_CELLS or a line past
 * EMBOSSER_PAGE_LINES is fault overflow, so the carriage is never sent past its
 * travel.
 */
void emboss_pipeline_cell(emboss_pipeline *pipeline, uint8_t dot_mask);
void emboss_pipeline_newline(emboss_pipeline *pipeline);
void emboss_pipeline_form_feed(emboss_pipeline *pipeline);

/* Close the open job and eject its last sheet. The caller applies the idle gap. */
void emboss_pipeline_finish(emboss_pipeline *pipeline);

/*
 * Nonzero lets the motors run. Zero drops enable without entering fault.
 * The Spider stays disarmed until a heartbeat.
 */
void emboss_pipeline_set_armed(emboss_pipeline *pipeline, int armed);

/*
 * Zero means the sensor sees no paper: the next cell, newline, or form feed
 * faults with paper and does not move. Nonzero means paper is loaded.
 * Until this is called, no sensor is fitted and motion runs as usual.
 */
void emboss_pipeline_set_paper_present(emboss_pipeline *pipeline, int present);

/* Drop cuts motor power. No further motion until clear_fault. */
void emboss_pipeline_safety_cut(emboss_pipeline *pipeline);

/* Paper, motion, or overflow. Disables motors and publishes the reason. */
void emboss_pipeline_fault(emboss_pipeline *pipeline, braillatron_fault_reason reason);

/*
 * Leave fault. Nothing moves yet. The next command homes everything first and
 * ejects the interrupted sheet, because half its cells may be missing a column
 * and a half cell reads as a different letter. The sender then repeats that
 * whole page. After a paper fault the sheet is not ejected: new paper has been
 * loaded by hand at the top of a page.
 */
void emboss_pipeline_clear_fault(emboss_pipeline *pipeline);

/* The same, and keep motors disabled until set_armed(1). */
void emboss_pipeline_clear_fault_held(emboss_pipeline *pipeline);

/*
 * Drop the job and leave any fault. A sheet that was started is ejected before
 * the next job, or by the next form feed.
 */
void emboss_pipeline_cancel(emboss_pipeline *pipeline);

int32_t emboss_pipeline_x_um(const emboss_pipeline *pipeline);
int32_t emboss_pipeline_page_y_um(const emboss_pipeline *pipeline);
int32_t emboss_pipeline_page_line(const emboss_pipeline *pipeline);
int64_t emboss_pipeline_fed_um(const emboss_pipeline *pipeline);
braillatron_job_state emboss_pipeline_state(const emboss_pipeline *pipeline);
int emboss_pipeline_motors_enabled(const emboss_pipeline *pipeline);
const char *emboss_pipeline_filename(const emboss_pipeline *pipeline);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_PIPELINE_H */
