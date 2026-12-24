/*
 * Sorts what arrives over USB: a braille file, or a setting that someone typed.
 *
 * A file ends after 1.5 seconds of silence. A setting is one line that starts
 * with BRFSET. People type slowly, so the start of a possible setting waits
 * much longer before it is given up.
 *
 * A computer's serial port may echo what this machine says. If that counted as a
 * file, the machine would print its own words, answer, and print that too. So
 * every line it says starts with BRFSTAT or BRFSAY, and such lines are ignored.
 *
 * Also checks that a file is braille text, so that a Word file or a PDF does
 * not turn into pages of nonsense.
 */

#ifndef EMBOSS_INBOX_H
#define EMBOSS_INBOX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EMBOSS_SETTING_PREFIX "BRFSET"
#define EMBOSS_STATUS_PREFIX "BRFSTAT"
#define EMBOSS_ANSWER_PREFIX "BRFSAY"
#define EMBOSS_SETTING_CAP 128u
#define EMBOSS_FILE_SILENCE_MS 1500u
#define EMBOSS_TYPING_MS 60000u

typedef struct emboss_file_check {
    uint8_t start[8];
    size_t start_len;
    int braille; /* it has something to print */
    int wrong;   /* it is some other kind of file */
} emboss_file_check;

void emboss_file_check_init(emboss_file_check *check);
/* Zero as soon as it cannot be a braille file. */
int emboss_file_check_feed(emboss_file_check *check, const uint8_t *data, size_t len);

typedef struct emboss_inbox_calls {
    void *user;
    int (*open)(void *user);  /* zero if a job is under way: the bytes wait */
    void (*data)(void *user, const uint8_t *data, size_t len);
    void (*close)(void *user);
    void (*setting)(void *user, const char *line); /* what came after BRFSET */
} emboss_inbox_calls;

typedef struct emboss_inbox {
    emboss_inbox_calls calls;
    int mode;
    char line[EMBOSS_SETTING_CAP];
    size_t len;
    int too_long;
    int after_return;
    int after_echo;
    uint64_t last_ms;
} emboss_inbox;

void emboss_inbox_init(emboss_inbox *inbox, const emboss_inbox_calls *calls);
/* Returns how many bytes were taken. Offer the rest again later. */
size_t emboss_inbox_feed(emboss_inbox *inbox, const uint8_t *data, size_t len, uint64_t now_ms);
/* A file is arriving. Say nothing until it ends, in case of an echo. */
int emboss_inbox_receiving(const emboss_inbox *inbox);
/* Call often. Ends a file after its silence. */
void emboss_inbox_poll(emboss_inbox *inbox, uint64_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_INBOX_H */
