#include "emboss_machine.h"

#include <string.h>

#define FIRST_SOCKET EMBOSS_STEPS_SOCKET_X
#define LAST_SOCKET EMBOSS_STEPS_SOCKET_PRESS

#if EMBOSSER_VERSION == 2
/* 57 % of the big motors' rating, so the carriage motor stays cool enough for its
 * plastic mount (see mechanical/analysis/motor_heat.py), and 70 % of the small
 * ones'. Half of that to hold still. */
static const emboss_driver_setup carriage = {.run_ma = 850, .hold_ma = 425, .sense_mohm = 110};
static const emboss_driver_setup wheel = {.run_ma = 560, .hold_ma = 280, .sense_mohm = 110};
#define feed carriage
#define press carriage
#else
/*
 * UNMEASURED. These are the starting currents in the version 3 plan, and no motor
 * has been run with them. The feed must hold still paper with half, because it is
 * hot and near a left hand. The press is set no higher than planned, because it
 * could push hundreds of newtons into a jam.
 */
static const emboss_driver_setup carriage = {.run_ma = 850, .hold_ma = 425, .sense_mohm = 110};
static const emboss_driver_setup feed = {.run_ma = 1200, .hold_ma = 600, .sense_mohm = 110};
static const emboss_driver_setup wheel = {.run_ma = 650, .hold_ma = 325, .sense_mohm = 110};
static const emboss_driver_setup press = {.run_ma = 1050, .hold_ma = 525, .sense_mohm = 110};
#endif

void emboss_machine_design(emboss_machine_config *config)
{
    memset(config, 0, sizeof *config);
    config->timing = emboss_cycle_design;
    config->homing = emboss_homing_design;
    config->driver[EMBOSS_STEPS_SOCKET_X] = carriage;
    config->driver[EMBOSS_STEPS_SOCKET_Y] = feed;
    config->driver[EMBOSS_STEPS_SOCKET_WHEEL_A] = wheel;
    config->driver[EMBOSS_STEPS_SOCKET_WHEEL_B] = wheel;
    config->driver[EMBOSS_STEPS_SOCKET_PRESS] = press;
    config->power_on_mv = 20000;
    config->power_off_mv = 18000;
    config->power_steady_us = 100000;
    config->paper_steady_us = 20000;
    config->idle_us = 60000000;
    config->idle_ma = 200;
}

void emboss_machine_slow(emboss_machine_config *config)
{
    emboss_cycle_timing *timing = &config->timing;

    emboss_machine_design(config);
    timing->x_accel /= 4;
    timing->x_speed /= 2;
    timing->y_accel /= 4;
    timing->y_speed /= 2;
    timing->wheel_accel /= 4;
    timing->wheel_speed /= 2;
    timing->settle_us *= 2;
    timing->min_clear_us *= 2;
    timing->stroke_us *= 2;
}

static uint64_t now_us(emboss_machine *machine)
{
    return machine->hal.now_us(machine->hal.user);
}

static uint64_t now_ms(emboss_machine *machine)
{
    return now_us(machine) / 1000u;
}

/* ---------------------------------------------------------------- drivers */

typedef struct driver_wire {
    emboss_machine *machine;
    uint8_t socket;
} driver_wire;

static int driver_exchange(void *user, const uint8_t *data, size_t len, uint8_t *reply, size_t want)
{
    driver_wire *wire = user;
    emboss_hal *hal = &wire->machine->hal;

    hal->idle(hal->user);
    return hal->driver(hal->user, wire->socket, data, len, reply, want);
}

int emboss_machine_driver_ok(emboss_machine *machine, uint8_t socket)
{
    driver_wire wire = {machine, socket};
    tmc2209_link link = {&wire, driver_exchange};

    return tmc2209_healthy(&link);
}

int emboss_machine_set_up_drivers(emboss_machine *machine)
{
    uint8_t socket;
    int ok = 1;

    for (socket = FIRST_SOCKET; socket <= LAST_SOCKET; socket++) {
        driver_wire wire = {machine, socket};
        tmc2209_link link = {&wire, driver_exchange};

        if (!tmc2209_setup(&link, &machine->config.driver[socket])) {
            ok = 0;
        }
    }
    machine->idling = 0;
    return ok;
}

/* Less holding current after a minute with nothing to do, so nothing heats up. */
static void set_idling(emboss_machine *machine, int idling)
{
    uint8_t socket;

    if (machine->idling == idling || !machine->powered) {
        return;
    }
    machine->idling = idling;
    for (socket = FIRST_SOCKET; socket <= LAST_SOCKET; socket++) {
        const emboss_driver_setup *setup = &machine->config.driver[socket];
        driver_wire wire = {machine, socket};
        tmc2209_link link = {&wire, driver_exchange};

        if (!tmc2209_set_hold(&link, setup, idling ? machine->config.idle_ma : setup->hold_ma)) {
            emboss_pipeline_fault(&machine->pipeline, BRAILLATRON_PRINT_FAULT_MOTION);
            return;
        }
    }
}

/* ------------------------------------------------------------------- link */

static void queue_put(emboss_machine *machine, uint8_t opcode, uint8_t mask)
{
    size_t slot = (machine->queue_head + machine->queue_len) % EMBOSS_QUEUE;

    if (machine->queue_len == EMBOSS_QUEUE) {
        machine->queue_len = 0;
        emboss_pipeline_fault(&machine->pipeline, BRAILLATRON_PRINT_FAULT_OVERFLOW);
        return;
    }
    machine->queue[slot].opcode = opcode;
    machine->queue[slot].mask = mask;
    machine->queue_len++;
}

static uint8_t report_bits(const emboss_machine *machine)
{
    return (uint8_t)((machine->power_seen ? EMBOSS_REPORT_POWER : 0u) |
                     (machine->powered ? EMBOSS_REPORT_READY : 0u) |
                     (machine->queue_len > 0 || machine->working ? EMBOSS_REPORT_BUSY : 0u));
}

static void report(emboss_machine *machine)
{
    uint8_t payload[EMBOSS_REPORT_BYTES];
    uint8_t frame[16];
    size_t n;

    payload[0] = (uint8_t)emboss_pipeline_state(&machine->pipeline);
    payload[1] = (uint8_t)machine->pipeline.fault;
    payload[2] = report_bits(machine);
    payload[3] = machine->spider.pages_done;
    payload[4] = (uint8_t)machine->page_ops;
    payload[5] = (uint8_t)(machine->page_ops >> 8);
    machine->reported = payload[2] & (EMBOSS_REPORT_POWER | EMBOSS_REPORT_READY);
    n = embosser_link_encode(frame, sizeof frame, EMBOSS_LINK_OP_REPORT, payload, sizeof payload);
    machine->hal.link_write(machine->hal.user, frame, n);
}

/* Zero, and a fault, if some of the page never arrived. */
static int whole_page(emboss_machine *machine, const uint8_t *payload, uint8_t len)
{
    unsigned got = machine->page_ops;

    machine->page_ops = 0;
    if (len != 2 || (payload[0] | (unsigned)payload[1] << 8) == got ||
        emboss_pipeline_state(&machine->pipeline) == BRAILLATRON_JOB_FAULT) {
        return 1;
    }
    machine->queue_len = 0;
    emboss_pipeline_fault(&machine->pipeline, BRAILLATRON_PRINT_FAULT_MOTION);
    return 0;
}

static void take_message(emboss_machine *machine, uint8_t opcode, const uint8_t *payload,
                         uint8_t len)
{
    switch (opcode) {
    case EMBOSS_LINK_OP_HEARTBEAT:
        emboss_spider_message(&machine->spider, opcode, payload, len, now_ms(machine));
        report(machine);
        break;
    case EMBOSS_LINK_OP_CELL:
        if (len == 1) {
            machine->page_ops++;
            queue_put(machine, opcode, payload[0]);
        }
        break;
    case EMBOSS_LINK_OP_NEWLINE:
        machine->page_ops++;
        queue_put(machine, opcode, 0);
        break;
    case EMBOSS_LINK_OP_FORMFEED:
    case EMBOSS_LINK_OP_FINISH:
        if (whole_page(machine, payload, len)) {
            queue_put(machine, opcode, 0);
        }
        break;
    case EMBOSS_LINK_OP_CLEAR_FAULT:
        if (emboss_pipeline_state(&machine->pipeline) != BRAILLATRON_JOB_FAULT) {
            break; /* a repeat of one that has already worked */
        }
        machine->queue_len = 0;
        machine->page_ops = 0;
        queue_put(machine, opcode, 0);
        break;
    case EMBOSS_LINK_OP_CANCEL:
        machine->page_ops = 0;
        machine->queue_len = 0; /* it belongs to the page that was stopped */
        queue_put(machine, opcode, 0);
        break;
    default:
        queue_put(machine, opcode, 0);
        break;
    }
}

static void read_link(emboss_machine *machine)
{
    uint8_t data[64];
    size_t n = machine->hal.link_read(machine->hal.user, data, sizeof data);
    size_t i;

    for (i = 0; i < n; i++) {
        uint8_t opcode = 0;
        uint8_t payload[EMBOSS_LINK_MAX_PAYLOAD];
        uint8_t len = 0;

        if (embosser_link_parser_feed(&machine->parser, data[i], &opcode, payload, &len)) {
            take_message(machine, opcode, payload, len);
        }
    }
}

static void write_link(void *user, const uint8_t *frame, size_t len)
{
    emboss_machine *machine = user;

    machine->hal.link_write(machine->hal.user, frame, len);
}

/* ---------------------------------------------------------------- sensors */

/* Losing power is acted on here. Getting it back waits for watch_power_return. */
static void watch_power(emboss_machine *machine)
{
    uint32_t mv = machine->hal.supply_mv(machine->hal.user);

    if (mv >= machine->config.power_off_mv) {
        machine->power_low_run = 0;
    } else {
        machine->power_seen = 0;
        machine->power_low_run++;
    }
    if (machine->powered && machine->power_low_run >= 2) {
        emboss_motion_halt(&machine->motion);
        machine->powered = 0;
        machine->motion.allowed = 0;
        emboss_spider_set_motor_power(&machine->spider, 0);
    }
    if (mv >= machine->config.power_on_mv && !machine->power_seen) {
        machine->power_seen = 1;
        machine->power_since_us = now_us(machine);
    }
}

static void watch_power_return(emboss_machine *machine)
{
    if (machine->powered || !machine->power_seen ||
        now_us(machine) - machine->power_since_us < machine->config.power_steady_us) {
        return;
    }
    if (!emboss_machine_set_up_drivers(machine)) {
        machine->power_since_us = now_us(machine); /* try again shortly */
        return;
    }
    machine->powered = 1;
    machine->motion.allowed = 1;
    emboss_spider_set_motor_power(&machine->spider, 1);
}

static void watch_paper(emboss_machine *machine)
{
    int raw = machine->hal.input(machine->hal.user, EMBOSS_INPUT_PAPER) != 0;

    if (raw != machine->paper_raw) {
        machine->paper_raw = raw;
        machine->paper_since_us = now_us(machine);
    } else if (raw != machine->paper &&
               now_us(machine) - machine->paper_since_us >= machine->config.paper_steady_us) {
        machine->paper = raw;
    }
    emboss_pipeline_set_paper_present(&machine->pipeline, machine->paper);
}

/* Runs all the time, also from inside a move. */
static void service(void *user)
{
    emboss_machine *machine = user;

    watch_power(machine);
    read_link(machine);
    watch_paper(machine);
    emboss_spider_poll(&machine->spider, now_ms(machine));
    if ((report_bits(machine) & (EMBOSS_REPORT_POWER | EMBOSS_REPORT_READY)) != machine->reported) {
        report(machine);
    }
    if (machine->motion.guard) {
        machine->motion.guard = 0;
        emboss_pipeline_fault(&machine->pipeline, BRAILLATRON_PRINT_FAULT_MOTION);
    }
    machine->hal.idle(machine->hal.user);
}

/* -------------------------------------------------------------------- run */

/* A driver that lost its settings, overheated, or shorted shows up here. */
static int ready_to_home(void *user)
{
    emboss_machine *machine = user;
    uint8_t socket;

    for (socket = FIRST_SOCKET; socket <= LAST_SOCKET; socket++) {
        if (!machine->powered || !emboss_machine_driver_ok(machine, socket)) {
            return 0;
        }
    }
    return 1;
}

void emboss_machine_init(emboss_machine *machine, const emboss_machine_config *config,
                         const emboss_hal *hal)
{
    static const emboss_axis_drive x_drive = {EMBOSS_STEPS_X_ROTATION_UM,
                                              EMBOSS_STEPS_FULL_STEPS_PER_REV,
                                              EMBOSS_STEPS_MICROSTEPS};
    static const emboss_axis_drive y_drive = {EMBOSS_STEPS_Y_ROTATION_UM,
                                              EMBOSS_STEPS_FULL_STEPS_PER_REV,
                                              EMBOSS_STEPS_MICROSTEPS};
    emboss_board board;
    emboss_motor motor;

    memset(machine, 0, sizeof *machine);
    machine->config = *config;
    machine->hal = *hal;
    embosser_link_parser_init(&machine->parser);
    emboss_motion_init(&machine->motion, hal, &config->homing, service, ready_to_home, machine);
    emboss_motion_as_board(&machine->motion, &board);
    emboss_cycle_init(&machine->cycle, &machine->pipeline, &board, &config->timing, &x_drive,
                      &y_drive);
    emboss_cycle_as_motor(&machine->cycle, &motor);
    emboss_pipeline_init(&machine->pipeline, &motor, machine->status, sizeof machine->status);
    emboss_spider_init(&machine->spider, &machine->pipeline, write_link, machine);
    /* Start as if Stop had been pressed. Only Go gets past this. */
    emboss_spider_set_motor_power(&machine->spider, 0);
    machine->busy_us = now_us(machine);
}

void emboss_machine_run(emboss_machine *machine)
{
    uint8_t opcode;
    uint8_t mask;

    service(machine);
    watch_power_return(machine);
    if (machine->queue_len == 0) {
        if (now_us(machine) - machine->busy_us >= machine->config.idle_us &&
            !emboss_motion_moving(&machine->motion)) {
            set_idling(machine, 1);
        }
        return;
    }
    opcode = machine->queue[machine->queue_head].opcode;
    mask = machine->queue[machine->queue_head].mask;
    if (!machine->spider.armed && opcode != EMBOSS_LINK_OP_CLEAR_FAULT &&
        opcode != EMBOSS_LINK_OP_CANCEL &&
        emboss_pipeline_state(&machine->pipeline) != BRAILLATRON_JOB_FAULT) {
        return; /* the page waits for a heartbeat; without one it would be lost */
    }
    machine->queue_head = (machine->queue_head + 1) % EMBOSS_QUEUE;
    machine->queue_len--;
    set_idling(machine, 0);
    machine->working = 1;
    emboss_spider_message(&machine->spider, opcode, &mask,
                          opcode == EMBOSS_LINK_OP_CELL ? 1 : 0, now_ms(machine));
    machine->working = 0;
    machine->busy_us = now_us(machine);
}
