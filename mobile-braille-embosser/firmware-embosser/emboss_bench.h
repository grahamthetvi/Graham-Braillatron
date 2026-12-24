/*
 * Typed commands for trying loose motors and sensors, one at a time. It takes
 * the place of the ESP32-S3 on the same serial port, in plain text.
 *
 * It does not check that the pins are clear, so it is only for motors with
 * nothing on their shafts. Motors are off except while a command moves one.
 * Any key stops it.
 */

#ifndef EMBOSS_BENCH_H
#define EMBOSS_BENCH_H

#include "emboss_machine.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emboss_bench {
    emboss_machine machine; /* only its drivers and its motion are used */
    char line[32];
    size_t len;
    int ready; /* a whole line has been typed */
    int stopped;
} emboss_bench;

void emboss_bench_init(emboss_bench *bench, const emboss_machine_config *config,
                       const emboss_hal *hal);
void emboss_bench_run(emboss_bench *bench);

#ifdef __cplusplus
}
#endif

#endif /* EMBOSS_BENCH_H */
