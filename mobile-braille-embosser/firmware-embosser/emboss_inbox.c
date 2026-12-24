#include "emboss_inbox.h"

#include <string.h>

enum { WAITING = 0, SETTING, IN_FILE, ECHO };

#define PREFIX_LEN (sizeof EMBOSS_SETTING_PREFIX - 1)

void emboss_file_check_init(emboss_file_check *check)
{
    memset(check, 0, sizeof *check);
}

int emboss_file_check_feed(emboss_file_check *check, const uint8_t *data, size_t len)
{
    /* PostScript, PDF, and a web browser talking to the wrong port. */
    static const char *const others[] = {"%!PS", "%PDF", "GET /", "POST /", "HEAD /", "OPTIONS "};
    size_t i;

    for (i = 0; i < len && !check->wrong; i++) {
        uint8_t c = data[i];

        if (check->start_len < sizeof check->start) {
            check->start[check->start_len++] = c;
        }
        if (c > 0x20 && c < 0x7F) {
            check->braille = 1;
        } else if (c != ' ' && c != '\r' && c != '\n' && c != '\f' && c != '\t' && c != 0x1A) {
            check->wrong = 1;
        }
    }
    for (i = 0; i < sizeof others / sizeof others[0]; i++) {
        size_t n = strlen(others[i]);

        if (check->start_len >= n && memcmp(check->start, others[i], n) == 0) {
            check->wrong = 1;
        }
    }
    return !check->wrong;
}

void emboss_inbox_init(emboss_inbox *inbox, const emboss_inbox_calls *calls)
{
    memset(inbox, 0, sizeof *inbox);
    inbox->calls = *calls;
}

static void restart(emboss_inbox *inbox)
{
    inbox->mode = WAITING;
    inbox->len = 0;
    inbox->too_long = 0;
}

/* The line so far was a file after all. Zero if no file can be taken now. */
static int start_file(emboss_inbox *inbox)
{
    if (!inbox->calls.open(inbox->calls.user)) {
        return 0;
    }
    if (inbox->len > 0) {
        inbox->calls.data(inbox->calls.user, (const uint8_t *)inbox->line, inbox->len);
    }
    restart(inbox);
    inbox->mode = IN_FILE;
    return 1;
}

static void end_setting(emboss_inbox *inbox)
{
    const char *line = inbox->line + PREFIX_LEN;

    while (inbox->len > PREFIX_LEN && inbox->line[inbox->len - 1] == ' ') {
        inbox->len--;
    }
    inbox->line[inbox->len] = '\0';
    while (*line == ' ') {
        line++;
    }
    inbox->calls.setting(inbox->calls.user, inbox->too_long ? "too long" : line);
    memset(inbox->line, 0, sizeof inbox->line); /* it may have held a password */
    restart(inbox);
}

static int is_setting(const emboss_inbox *inbox, uint8_t c)
{
    if (memcmp(inbox->line, EMBOSS_SETTING_PREFIX, inbox->len < PREFIX_LEN ? inbox->len : PREFIX_LEN) != 0) {
        return 0;
    }
    if (inbox->len < PREFIX_LEN) {
        return c == (uint8_t)EMBOSS_SETTING_PREFIX[inbox->len];
    }
    return c == ' ' || c == '\r' || c == '\n';
}

/* The line so far, and this character, could be something this machine said. */
static int is_echo(const emboss_inbox *inbox, uint8_t c)
{
    static const char *const said[] = {EMBOSS_STATUS_PREFIX " ", EMBOSS_ANSWER_PREFIX " "};
    size_t i;

    for (i = 0; i < sizeof said / sizeof said[0]; i++) {
        if (inbox->len < strlen(said[i]) && memcmp(inbox->line, said[i], inbox->len) == 0 &&
            c == (uint8_t)said[i][inbox->len]) {
            return 1;
        }
    }
    return 0;
}

int emboss_inbox_receiving(const emboss_inbox *inbox)
{
    return inbox->mode == IN_FILE;
}

size_t emboss_inbox_feed(emboss_inbox *inbox, const uint8_t *data, size_t len, uint64_t now_ms)
{
    size_t i = 0;

    emboss_inbox_poll(inbox, now_ms);
    while (i < len) {
        uint8_t c = data[i];

        inbox->last_ms = now_ms;
        if (inbox->mode == IN_FILE) {
            inbox->calls.data(inbox->calls.user, data + i, len - i);
            return len;
        }
        if (inbox->mode == ECHO) {
            if (c == '\r' || c == '\n') {
                restart(inbox);
                inbox->after_echo = 1;
            }
            i++;
            continue;
        }
        if (inbox->mode == WAITING) {
            /* An echo can turn one line ending into several. */
            if (inbox->after_echo && (c == '\r' || c == '\n')) {
                i++;
                continue;
            }
            inbox->after_echo = 0;
            /* The second half of a line ending is not the start of a file. */
            if (inbox->after_return && c == '\n') {
                inbox->after_return = 0;
                i++;
                continue;
            }
            if (!is_setting(inbox, c) && is_echo(inbox, c)) {
                inbox->after_return = 0;
                inbox->line[inbox->len++] = (char)c;
                i++;
                if (c == ' ') {
                    inbox->mode = ECHO;
                }
                continue;
            }
            if (!is_setting(inbox, c)) {
                if (!start_file(inbox)) {
                    return i;
                }
                inbox->after_return = 0;
                continue;
            }
            inbox->after_return = 0;
            if (inbox->len < PREFIX_LEN) {
                inbox->line[inbox->len++] = (char)c;
                i++;
                continue;
            }
            inbox->mode = SETTING;
        }
        i++;
        if (c == '\r' || c == '\n') {
            inbox->after_return = c == '\r';
            end_setting(inbox);
        } else if (c == 0x08 || c == 0x7F) { /* backspace */
            inbox->len -= inbox->len > PREFIX_LEN;
        } else if (inbox->len + 1 < sizeof inbox->line) {
            inbox->line[inbox->len++] = (char)c;
        } else {
            inbox->too_long = 1;
        }
    }
    return i;
}

void emboss_inbox_poll(emboss_inbox *inbox, uint64_t now_ms)
{
    uint64_t quiet = now_ms - inbox->last_ms;

    if (inbox->mode == IN_FILE) {
        if (quiet >= EMBOSS_FILE_SILENCE_MS) {
            inbox->calls.close(inbox->calls.user);
            restart(inbox);
        }
        return;
    }
    if (quiet >= EMBOSS_FILE_SILENCE_MS) {
        inbox->after_echo = 0;
        if (inbox->mode == ECHO) {
            restart(inbox);
        }
    }
    if (inbox->len > 0 && quiet >= EMBOSS_TYPING_MS) {
        memset(inbox->line, 0, sizeof inbox->line);
        restart(inbox);
    }
}
