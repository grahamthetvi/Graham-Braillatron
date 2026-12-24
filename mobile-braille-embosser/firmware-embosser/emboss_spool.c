#include "emboss_spool.h"

#include <string.h>

void emboss_spool_init(emboss_spool *spool, const emboss_flash *flash)
{
    uint32_t i;

    memset(spool, 0, sizeof *spool);
    spool->flash = *flash;
    /* Every used sector is written from its first byte, and a file never holds 0xFF. */
    for (i = 0; i < flash->size / EMBOSS_SECTOR; i++) {
        uint8_t first = 0;

        if (!flash->read(flash->user, i * EMBOSS_SECTOR, &first, 1) || first != 0xFFu) {
            spool->used = i + 1;
        }
    }
}

void emboss_spool_start(emboss_spool *spool)
{
    spool->length = 0;
    spool->failed = 0;
}

int emboss_spool_write(emboss_spool *spool, const uint8_t *data, size_t len)
{
    if (spool->failed || len > spool->flash.size - spool->length) {
        spool->failed = 1;
        return 0;
    }
    while (len > 0) {
        uint32_t sector = spool->length / EMBOSS_SECTOR;
        uint32_t within = spool->length % EMBOSS_SECTOR;
        size_t n = EMBOSS_SECTOR - within;

        if (n > len) {
            n = len;
        }
        if (within == 0) {
            if (sector < spool->used &&
                !spool->flash.erase(spool->flash.user, spool->length)) {
                spool->failed = 1;
                return 0;
            }
            if (sector >= spool->used) {
                spool->used = sector + 1;
            }
        }
        if (!spool->flash.write(spool->flash.user, spool->length, data, n)) {
            spool->failed = 1;
            return 0;
        }
        spool->length += (uint32_t)n;
        data += n;
        len -= n;
    }
    return 1;
}

size_t emboss_spool_read(const emboss_spool *spool, uint32_t at, uint8_t *data, size_t len)
{
    if (at >= spool->length) {
        return 0;
    }
    if (len > spool->length - at) {
        len = spool->length - at;
    }
    return spool->flash.read(spool->flash.user, at, data, len) ? len : 0;
}

int emboss_spool_wipe(emboss_spool *spool)
{
    if (spool->used == 0) {
        return 0;
    }
    spool->length = 0;
    if (spool->flash.erase(spool->flash.user, (spool->used - 1) * EMBOSS_SECTOR)) {
        spool->used--;
        return 1;
    }
    return 0;
}
