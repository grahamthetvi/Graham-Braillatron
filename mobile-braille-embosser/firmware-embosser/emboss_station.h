/*
 * The whole ESP32-S3, apart from its pins, its flash, USB, and Wi-Fi. It reads
 * Paper, Go, and Info, drives the beeper and pulse pad, and feeds one stored
 * file at a time to emboss_radio.
 *
 * Go counts only if it was pressed after the machine stopped, and only if it
 * was that press that pulled the relay in. Someone who holds Go while Stop is
 * released has to let go and press again. Go acts when it is let go, so that
 * holding it can mean cancel. Nothing that comes over USB or Wi-Fi can clear a
 * fault.
 *
 * Every job starts with one long pulse. The motors move only after it.
 */

#ifndef EMBOSS_STATION_H
#define EMBOSS_STATION_H

#include "emboss_radio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EMBOSS_VERSION "0.1"
#define EMBOSS_FILE_MAX (2u * 1024u * 1024u)

typedef enum emboss_button {
    EMBOSS_BUTTON_PAPER = 0,
    EMBOSS_BUTTON_GO,
    EMBOSS_BUTTON_INFO,
    EMBOSS_BUTTONS
} emboss_button;

typedef struct emboss_station_hal {
    void *user;
    uint64_t (*now_ms)(void *user);
    int (*button)(void *user, emboss_button which); /* 1 while it is held down */
    void (*signal)(void *user, int on);             /* beeper and pulse pad together */
    size_t (*link_read)(void *user, uint8_t *data, size_t len);
    void (*link_write)(void *user, const uint8_t *data, size_t len);
    size_t (*file_read)(void *user, uint32_t at, uint8_t *data, size_t len);
    /* The network's name and this board's address, or empty strings. */
    void (*network)(void *user, char *name, size_t name_len, char *address, size_t address_len);
} emboss_station_hal;

typedef enum emboss_pattern {
    EMBOSS_PATTERN_NONE = 0,
    EMBOSS_PATTERN_MOVING,  /* one long: about to move */
    EMBOSS_PATTERN_STOPPED, /* one short: waiting for Go */
    EMBOSS_PATTERN_PAPER,   /* two short */
    EMBOSS_PATTERN_FAULT,   /* two long */
    EMBOSS_PATTERN_PAGE,    /* three short, once */
    EMBOSS_PATTERN_WELL     /* short, long: an answer, nothing is wrong */
} emboss_pattern;

typedef enum emboss_job_kind {
    EMBOSS_JOB_NONE = 0,
    EMBOSS_JOB_RECEIVING,
    EMBOSS_JOB_FILE,
    EMBOSS_JOB_STATUS_PAGE,
    EMBOSS_JOB_PAPER
} emboss_job_kind;

typedef struct emboss_button_state {
    int raw;
    int down;
    int held;  /* the hold has already been acted on */
    uint64_t raw_since;
    uint64_t down_at;
    int stopped_first; /* the machine was already stopped when it was pressed */
} emboss_button_state;

typedef struct emboss_station {
    emboss_station_hal hal;
    emboss_radio radio;
    embosser_link_parser parser;
    emboss_button_state button[EMBOSS_BUTTONS];
    /* what the Spider last said */
    braillatron_fault_reason fault;
    int heard; /* it has answered at least once */
    uint64_t started_at;
    uint64_t heard_at;
    uint8_t power;
    uint64_t power_at; /* when motor power last came on */
    int spider_quiet;  /* its last report showed nothing left to do */
    uint64_t beat_at;
    /* Go */
    int judging;
    uint64_t judge_at;
    int judge_cancel;
    int clearing;
    uint64_t clear_until;
    uint64_t send_at;
    int cancelling;
    /* the job */
    emboss_job_kind job;
    int warned;
    int sending;
    int finished; /* the last job was printed to its end */
    uint64_t go_at;
    uint32_t length;
    uint32_t offset;
    char page[512];
    uint8_t pages_seen;
    /* pulses */
    emboss_pattern playing;
    size_t part;
    int sounding;
    uint64_t part_until;
    emboss_pattern condition;
    uint64_t repeat_at;
} emboss_station;

void emboss_station_init(emboss_station *station, const emboss_station_hal *hal);

/* Call every few milliseconds, for ever. */
void emboss_station_run(emboss_station *station);

/*
 * A file is on its way. Zero if one is already here. Then store it, and call
 * received with its length, or 0 to give up. Received returns 0 if the job was
 * cancelled in the meantime.
 */
int emboss_station_receive(emboss_station *station);
int emboss_station_received(emboss_station *station, uint32_t length);

/* Nothing is arriving, waiting, or printing. */
int emboss_station_free(const emboss_station *station);

/* For BRFSTAT lines. */
braillatron_job_state emboss_station_state(const emboss_station *station,
                                           braillatron_fault_reason *fault);
/* The same in plain words, for people. */
const char *emboss_station_words(const emboss_station *station);

/* Uncontracted UEB in braille ASCII. Returns the length without the NUL. */
size_t emboss_braille(char *dst, size_t dst_len, const char *text);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_STATION_H */
