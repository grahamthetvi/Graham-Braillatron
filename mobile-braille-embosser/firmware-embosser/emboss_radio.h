/*
 * ESP32-S3 side of the embosser link. BRF bytes in, link frames out.
 * Does not step motors.
 *
 * It sends one page, then waits for the Spider to report done before it sends
 * the next. Until then it keeps a copy of the page, about 1 KB. If Stop, a
 * jam, or empty paper interrupts the page, pressing Go sends the whole page
 * again onto a fresh sheet, so no half-made cell is passed off as a letter.
 */

#ifndef EMBOSS_RADIO_H
#define EMBOSS_RADIO_H

#include "emboss_job.h"
#include "embosser_link.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Every cell and newline of a full page, its form feed, and one spare. */
#define EMBOSS_RADIO_PAGE_OPS (EMBOSSER_PAGE_LINES * (EMBOSSER_LINE_CELLS + 1) + 2)
/* What one input byte can add to the page after a page break. */
#define EMBOSS_RADIO_CARRY_OPS (EMBOSSER_LINE_CELLS * 2 + 4)

typedef struct emboss_radio {
    emboss_job job;
    void *user;
    void (*tx)(void *user, const uint8_t *frame, size_t len);
    uint8_t page[EMBOSS_RADIO_PAGE_OPS]; /* what this page sent, for a repeat */
    size_t page_len;
    uint8_t carry[EMBOSS_RADIO_CARRY_OPS]; /* belongs to the page after it */
    size_t carry_len;
    int beating; /* zero until the first heartbeat; the Spider ignores cells before it */
    int waiting; /* the page is complete and the Spider has not said done */
    int finish_wanted;
    int faulted;
    int repeat_wanted;
} emboss_radio;

void emboss_radio_init(emboss_radio *radio,
                       void (*tx)(void *user, const uint8_t *frame, size_t len), void *user);

/* Send at least every EMBOSS_LINK_HEARTBEAT_MS. After a resume, the first one
 * also repeats the interrupted page. */
void emboss_radio_heartbeat(emboss_radio *radio);

/*
 * Returns how many bytes were taken. Fewer than len means a page is still being
 * embossed, the Spider is in fault, or no heartbeat has gone out yet: keep the
 * rest and offer it again later.
 */
size_t emboss_radio_feed(emboss_radio *radio, const uint8_t *data, size_t len);

/* The file has ended. Call it only after every byte was taken. */
void emboss_radio_finish(emboss_radio *radio);

/* Every status frame from the Spider goes here. */
void emboss_radio_on_status(emboss_radio *radio, braillatron_job_state state,
                            braillatron_fault_reason fault);

/* Someone pressed Go after a fault. Clears it and repeats the page. */
void emboss_radio_resume(emboss_radio *radio);

/* Someone held Go. Forgets the job and clears any fault. */
void emboss_radio_cancel(emboss_radio *radio);

/* Someone pressed Paper. Ejects to the next page top. Zero if a job is under way. */
int emboss_radio_paper(emboss_radio *radio);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_RADIO_H */
