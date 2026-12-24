/*
 * Spider side of the embosser link. Link frames in, motor pipeline out.
 * Motors stay disabled until a heartbeat, and a gap of EMBOSS_LINK_HEARTBEAT_MS
 * is a safety cut.
 */

#ifndef EMBOSS_SPIDER_H
#define EMBOSS_SPIDER_H

#include "emboss_pipeline.h"
#include "embosser_link.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emboss_spider {
    emboss_pipeline *pipeline;
    embosser_link_parser parser;
    int armed;
    int motor_power_known;
    int motor_power;
    uint64_t last_heartbeat_ms;
    braillatron_job_state sent_state;
    braillatron_fault_reason sent_fault;
    int sent_valid;
    uint8_t pages_done;
    void *user;
    void (*tx)(void *user, const uint8_t *frame, size_t len);
} emboss_spider;

void emboss_spider_init(emboss_spider *spider, emboss_pipeline *pipeline,
                        void (*tx)(void *user, const uint8_t *frame, size_t len), void *user);

void emboss_spider_rx(emboss_spider *spider, const uint8_t *data, size_t len, uint64_t now_ms);
/*
 * One message that has already been checked. The board uses this so that a
 * heartbeat can be taken at once while cells wait their turn.
 */
void emboss_spider_message(emboss_spider *spider, uint8_t opcode, const uint8_t *payload,
                           uint8_t len, uint64_t now_ms);
void emboss_spider_poll(emboss_spider *spider, uint64_t now_ms);

/*
 * What the motor-supply sense wire says. Call it on every change and once at
 * start-up. Losing motor power (Stop, a window, the relay) is a safety cut.
 * Getting it back starts nothing: clear-fault is refused while the supply is
 * off, and Go has to be pressed. Until the first call, no sense wire is fitted.
 */
void emboss_spider_set_motor_power(emboss_spider *spider, int present);

/*
 * Motor stall. Disarms and takes the same safety cut as a heartbeat gap:
 * fault safety, motors off, and no later cells until clear-fault and a new
 * heartbeat. Does not re-arm.
 */
void emboss_spider_stall(emboss_spider *spider);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_SPIDER_H */
