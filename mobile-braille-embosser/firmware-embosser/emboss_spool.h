/*
 * Keeps one file in the ESP32-S3's flash while it is printed, so that nobody
 * has to leave a computer connected. It is wiped once it has been printed.
 *
 * Flash is erased one 4 KB piece at a time. The chip cannot run anything while
 * that happens, and the Spider stops the motors after a second without a
 * heartbeat, so bigger pieces are not safe.
 */

#ifndef EMBOSS_SPOOL_H
#define EMBOSS_SPOOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EMBOSS_SECTOR 4096u

typedef struct emboss_flash {
    void *user;
    uint32_t size;
    int (*read)(void *user, uint32_t at, void *data, size_t len);
    int (*write)(void *user, uint32_t at, const void *data, size_t len);
    int (*erase)(void *user, uint32_t at); /* one sector */
} emboss_flash;

typedef struct emboss_spool {
    emboss_flash flash;
    uint32_t length;
    uint32_t used; /* sectors, from the start, that may hold something */
    int failed;
} emboss_spool;

/* Finds what an earlier power cut left behind, so that it gets wiped. */
void emboss_spool_init(emboss_spool *spool, const emboss_flash *flash);
void emboss_spool_start(emboss_spool *spool);
/* Zero if the file is too big or the flash failed. */
int emboss_spool_write(emboss_spool *spool, const uint8_t *data, size_t len);
size_t emboss_spool_read(const emboss_spool *spool, uint32_t at, uint8_t *data, size_t len);
/* Wipes one sector. Call until it returns 0, only while no file is wanted. */
int emboss_spool_wipe(emboss_spool *spool);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_SPOOL_H */
