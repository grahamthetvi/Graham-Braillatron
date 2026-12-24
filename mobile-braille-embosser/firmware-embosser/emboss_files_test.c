#include "emboss_inbox.h"
#include "emboss_spool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* What comes in over USB, and the pretend flash it is kept in. */

#define FLASH (5u * EMBOSS_SECTOR)

static int failures = 0;

static void expect(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

/* ------------------------------------------------------------------ inbox */

static char got[512];
static size_t got_len;
static int opened;
static int closed;
static int busy;
static char setting[160];
static int settings;

static int on_open(void *user)
{
    (void)user;
    if (busy) {
        return 0;
    }
    opened++;
    got_len = 0;
    return 1;
}

static void on_data(void *user, const uint8_t *data, size_t len)
{
    (void)user;
    if (got_len + len < sizeof got) {
        memcpy(got + got_len, data, len);
        got_len += len;
        got[got_len] = '\0';
    }
}

static void on_close(void *user)
{
    (void)user;
    closed++;
}

static void on_setting(void *user, const char *line)
{
    (void)user;
    (void)snprintf(setting, sizeof setting, "%s", line);
    settings++;
}

static emboss_inbox inbox;
static uint64_t now;

/* Bytes one at a time, this many milliseconds apart. */
static size_t type(const char *text, uint64_t apart)
{
    size_t i;

    for (i = 0; text[i] != '\0'; i++) {
        now += apart;
        emboss_inbox_poll(&inbox, now);
        if (emboss_inbox_feed(&inbox, (const uint8_t *)text + i, 1, now) == 0) {
            break;
        }
    }
    return i;
}

static void quiet(uint64_t time)
{
    now += time;
    emboss_inbox_poll(&inbox, now);
}

static void test_inbox(void)
{
    static const emboss_inbox_calls calls = {NULL, on_open, on_data, on_close, on_setting};
    static const char file[] = "BRF1 my.brf\nBRFS ABC\f\n\nDEF";
    char longest[300];

    emboss_inbox_init(&inbox, &calls);
    now = 1000000;
    expect(emboss_inbox_feed(&inbox, (const uint8_t *)file, strlen(file), now) == strlen(file),
           "a file is taken");
    quiet(1400);
    expect(closed == 0, "a short pause does not end it");
    quiet(200);
    expect(opened == 1 && closed == 1 && strcmp(got, file) == 0, "silence does, and nothing is lost");

    (void)type("BRFSET network My  Room\r\n", 3000);
    expect(settings == 1 && strcmp(setting, "network My  Room") == 0, "a setting typed slowly works");
    quiet(5000);
    expect(opened == 1, "and prints nothing");
    (void)type("BRFSET passwx\bord abc \n", 100);
    expect(settings == 2 && strcmp(setting, "password abc") == 0, "backspace works");
    (void)type("BRFSET\r", 100);
    expect(settings == 3 && setting[0] == '\0', "BRFSET alone asks for help");
    memset(longest, 'x', sizeof longest);
    memcpy(longest, "BRFSET ", 7);
    strcpy(longest + sizeof longest - 2, "\n");
    (void)type(longest, 1);
    expect(settings == 4 && strcmp(setting, "too long") == 0, "a long line is refused");
    (void)type("BRFS", 100);
    quiet(61000);
    (void)type("BRFSET info\n", 100);
    expect(settings == 5 && strcmp(setting, "info") == 0, "a forgotten start is dropped");
    (void)type("BRFSETTLE\n", 10);
    quiet(2000);
    expect(settings == 5 && strcmp(got, "BRFSETTLE\n") == 0, "a word that starts like one is text");

    busy = 1;
    expect(type("BRF1 x\nHELLO", 1) == 3, "while a job runs, a file waits");
    quiet(100);
    expect(opened == 2, "and is not opened");
    busy = 0;
    (void)type("1 x\nHELLO", 1);
    quiet(2000);
    expect(opened == 3 && strcmp(got, "BRF1 x\nHELLO") == 0, "until the job is over");
    busy = 1;
    (void)type("BRFSET info\n", 1);
    expect(settings == 6, "settings work during a job");

    /* The computer echoes what the machine says, with its line endings changed. */
    (void)type("BRFSTAT printing\n\n", 1);
    busy = 0;
    (void)type("BRFSAY Sent. It will start soon.\n\r\n\nBRFSTAT fault paper\r\n", 1);
    quiet(2000);
    expect(opened == 3 && settings == 6, "an echo is not a file");
    (void)type("BRFSAY Sent.\r\n\r\nBRFSTAT done\nBRFSET info\nBRFS NOT ONE\nBRFSAY X\n", 1);
    expect(emboss_inbox_receiving(&inbox), "a file is arriving");
    quiet(2000);
    expect(!emboss_inbox_receiving(&inbox), "and has ended");
    expect(settings == 7 && opened == 4 && strcmp(got, "BRFS NOT ONE\nBRFSAY X\n") == 0,
           "a file straight after one is whole");
    (void)type("BRFSAY cut of", 1);
    quiet(2000);
    (void)type("\n\nTOP\n", 1);
    quiet(2000);
    expect(opened == 5 && strcmp(got, "\n\nTOP\n") == 0, "blank lines at the top of a page stay");
}

static int looks_right(const char *data, size_t len)
{
    emboss_file_check check;
    size_t i;

    emboss_file_check_init(&check);
    for (i = 0; i < len; i++) {
        (void)emboss_file_check_feed(&check, (const uint8_t *)data + i, 1);
    }
    return !check.wrong && check.braille;
}

static void test_check(void)
{
    expect(looks_right("  ,! QUICK\r\n\f\x1A", 14), "braille is taken");
    expect(looks_right("!SH PAGE", 8) && looks_right("GET", 3), "even if it starts oddly");
    expect(!looks_right("PK\x03\x04", 4), "a Word file is not");
    expect(!looks_right("%PDF-1.7", 8), "nor a PDF");
    expect(!looks_right("%!PS-Adobe", 10), "nor PostScript");
    expect(!looks_right("GET / HTTP/1.1", 14), "nor a web request");
    expect(!looks_right("\xE2\xA0\x81", 3), "nor Unicode braille");
    expect(!looks_right(" \r\n\f", 4), "nor a file with nothing on it");
}

/* ------------------------------------------------------------------ spool */

static uint8_t flash[FLASH];
static int erases;
static int fail_writes;

static int flash_read(void *user, uint32_t at, void *data, size_t len)
{
    (void)user;
    expect(at + len <= FLASH, "reads stay inside");
    memcpy(data, flash + at, len);
    return 1;
}

static int flash_write(void *user, uint32_t at, const void *data, size_t len)
{
    size_t i;

    (void)user;
    expect(at + len <= FLASH, "writes stay inside");
    for (i = 0; i < len; i++) {
        flash[at + i] &= ((const uint8_t *)data)[i]; /* flash can only clear bits */
    }
    return !fail_writes;
}

static int flash_erase(void *user, uint32_t at)
{
    (void)user;
    expect(at % EMBOSS_SECTOR == 0 && at < FLASH, "one whole sector at a time");
    memset(flash + at, 0xFF, EMBOSS_SECTOR);
    erases++;
    return 1;
}

static void put(emboss_spool *spool, uint8_t *text, size_t len)
{
    size_t at = 0;

    emboss_spool_start(spool);
    while (at < len) {
        size_t n = 1 + (size_t)rand() % 700;

        n = n > len - at ? len - at : n;
        expect(emboss_spool_write(spool, text + at, n), "it is stored");
        at += n;
    }
}

static void expect_same(const emboss_spool *spool, const uint8_t *text, size_t len)
{
    static uint8_t back[FLASH];
    size_t at = 0;
    size_t n;

    while ((n = emboss_spool_read(spool, (uint32_t)at, back + at, 64)) > 0) {
        at += n;
    }
    expect(at == len && memcmp(back, text, len) == 0, "it reads back");
}

static void test_spool(void)
{
    static const emboss_flash chip = {NULL, FLASH, flash_read, flash_write, flash_erase};
    static uint8_t text[FLASH + 1];
    emboss_spool spool;
    size_t i;

    for (i = 0; i < sizeof text; i++) {
        text[i] = (uint8_t)(0x20 + rand() % 64);
    }
    memset(flash, 0xFF, sizeof flash);
    emboss_spool_init(&spool, &chip);
    expect(!emboss_spool_wipe(&spool), "new flash needs no wiping");
    put(&spool, text, 9000);
    expect_same(&spool, text, 9000);
    put(&spool, text + 100, FLASH);
    expect_same(&spool, text + 100, FLASH);
    expect(!emboss_spool_write(&spool, text, 1), "too big is refused");

    /* The power went while it was being wiped, or written over. */
    memset(flash, 0xFF, 2 * EMBOSS_SECTOR);
    emboss_spool_init(&spool, &chip);
    put(&spool, text + 7, 15000);
    expect_same(&spool, text + 7, 15000);

    while (emboss_spool_wipe(&spool)) {
    }
    for (i = 0; i < FLASH && flash[i] == 0xFF; i++) {
    }
    expect(i == FLASH, "nothing is left of the file");
    expect(emboss_spool_read(&spool, 0, text, 1) == 0, "or to be read");
    erases = 0;
    put(&spool, text, 9000);
    expect(erases == 0, "a wiped flash is quick to write");
    fail_writes = 1;
    emboss_spool_start(&spool);
    expect(!emboss_spool_write(&spool, text, 10) && !emboss_spool_write(&spool, text, 10),
           "a failing flash is reported");
}

int main(void)
{
    test_inbox();
    test_check();
    test_spool();
    if (failures != 0) {
        fprintf(stderr, "emboss_files_test: %d failed\n", failures);
        return 1;
    }
    printf("emboss_files_test: ok\n");
    return 0;
}
