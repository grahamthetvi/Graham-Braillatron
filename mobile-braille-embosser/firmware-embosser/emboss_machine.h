/*
 * The whole motor board, apart from its pins. It joins the link, the pipeline,
 * the timing, the step pulses, the motor drivers, and the sensors.
 *
 * Messages are read all the time, even in the middle of a move. A heartbeat is
 * taken at once. Cells wait in a queue that holds a full page. Clear-fault and
 * cancel throw away what is still waiting, because it belongs to the old page.
 * A page whose end does not match what was received has lost a message. That is
 * a fault, so nobody is handed a page with a missing cell.
 *
 * Nothing moves until motor power is there, all five drivers have confirmed
 * their settings, someone has pressed Go (clear-fault), and a heartbeat has
 * come. Losing motor power takes all of that back.
 */

#ifndef EMBOSS_MACHINE_H
#define EMBOSS_MACHINE_H

#include "emboss_motion.h"
#include "emboss_spider.h"
#include "emboss_tmc2209.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A page, what can follow it, and some to spare. 2 bytes each. */
#define EMBOSS_QUEUE 1100u

typedef struct emboss_machine_config {
    emboss_cycle_timing timing;
    emboss_homing homing;
    emboss_driver_setup driver[EMBOSS_SOCKETS];
    uint32_t power_on_mv;  /* motor power is back above this */
    uint32_t power_off_mv; /* and lost below this */
    uint32_t power_steady_us;
    uint32_t paper_steady_us;
    uint32_t idle_us;      /* then the holding current goes down */
    uint32_t idle_ma;
} emboss_machine_config;

/* The speeds in emboss_cycle_design. */
void emboss_machine_design(emboss_machine_config *config);
/* Half of those speeds and a quarter of the acceleration. Start with this. */
void emboss_machine_slow(emboss_machine_config *config);

typedef struct emboss_machine {
    emboss_machine_config config;
    emboss_hal hal;
    emboss_motion motion;
    emboss_cycle cycle;
    emboss_pipeline pipeline;
    emboss_spider spider;
    embosser_link_parser parser;
    char status[64];
    struct {
        uint8_t opcode;
        uint8_t mask;
    } queue[EMBOSS_QUEUE];
    size_t queue_head;
    size_t queue_len;
    uint16_t page_ops;     /* cells and newlines received of a page that has not ended */
    int working;           /* a message is being carried out */
    uint8_t reported;      /* the power bits in the last report */
    int powered;           /* motor power is there and the drivers are set up */
    int power_low_run;
    int power_seen;
    uint64_t power_since_us;
    int paper;
    int paper_raw;
    uint64_t paper_since_us;
    uint64_t busy_us;      /* the last time there was something to do */
    int idling;
} emboss_machine;

void emboss_machine_init(emboss_machine *machine, const emboss_machine_config *config,
                         const emboss_hal *hal);

/* Call for ever. It returns after at most one message has been carried out. */
void emboss_machine_run(emboss_machine *machine);

/* Sets up every driver, 3 to 7. Zero if one did not answer. */
int emboss_machine_set_up_drivers(emboss_machine *machine);
int emboss_machine_driver_ok(emboss_machine *machine, uint8_t socket);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_MACHINE_H */
