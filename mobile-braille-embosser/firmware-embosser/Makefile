# Host build of the embosser pipeline and the ESP32-S3 / Spider link.
# No ESP32 core and no stepper board. `make spider` and `make esp32` build the real programs.
#
# Everything is for version 3 of the machine unless EMBOSSER_VERSION=2 is given.
# `make check` tests both.
EMBOSSER_VERSION ?= 3
OUT := build/v$(EMBOSSER_VERSION)
CC := gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror
CPPFLAGS += -DEMBOSSER_VERSION=$(EMBOSSER_VERSION) -I../shared

PIPELINE_SRCS := emboss_pipeline.c emboss_job.c
LINK_SRCS := $(PIPELINE_SRCS) emboss_radio.c emboss_spider.c \
	../shared/embosser_link.c ../shared/protocol.c
STEPS_SRCS := emboss_steps.c emboss_pipeline.c emboss_job.c emboss_radio.c emboss_spider.c \
	../shared/embosser_link.c ../shared/protocol.c

CYCLE_SRCS := emboss_cycle.c emboss_steps.c $(PIPELINE_SRCS)
MACHINE_SRCS := emboss_machine.c emboss_motion.c emboss_tmc2209.c emboss_cycle.c $(STEPS_SRCS)
BENCH_SRCS := emboss_bench.c $(MACHINE_SRCS)
# emboss_machine_test runs whole pages, so its parts run side by side.
MACHINE_PARTS := $(addprefix machine-part-,0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22)

STATION_SRCS := emboss_station.c $(MACHINE_SRCS)
STATION_PARTS := $(addprefix station-part-,0 1 2 3 4 5 6 7 8 9 10)
FILES_SRCS := emboss_inbox.c emboss_spool.c

.PHONY: check check-one clean check-machine $(MACHINE_PARTS) $(STATION_PARTS) spider esp32

check:
	$(MAKE) check-one EMBOSSER_VERSION=3
	$(MAKE) check-one EMBOSSER_VERSION=2

TESTS := $(addprefix $(OUT)/,emboss_pipeline_test emboss_link_test emboss_steps_test \
	emboss_cycle_test emboss_bench_test emboss_files_test emboss_wire_test emboss_machine_test \
	emboss_station_test)

check-one: $(TESTS)
	./$(OUT)/emboss_pipeline_test
	./$(OUT)/emboss_link_test
	./$(OUT)/emboss_steps_test
	./$(OUT)/emboss_cycle_test
	./$(OUT)/emboss_bench_test
	./$(OUT)/emboss_files_test
	./$(OUT)/emboss_wire_test
	$(MAKE) -j4 check-machine

$(TESTS): | $(OUT)
$(OUT):
	mkdir -p $@

check-machine: $(MACHINE_PARTS) $(STATION_PARTS)
$(MACHINE_PARTS): machine-part-%: $(OUT)/emboss_machine_test
	./$(OUT)/emboss_machine_test $*
$(STATION_PARTS): station-part-%: $(OUT)/emboss_station_test
	./$(OUT)/emboss_station_test $*

# The real program for the motor board. Needs gcc-arm-none-eabi.
spider:
	$(MAKE) -C spider all

# The real program for the ESP32-S3. Needs PlatformIO (pip install platformio).
esp32:
	pio run -d esp32 -e $(if $(filter 2,$(EMBOSSER_VERSION)),version2,embosser)

$(OUT)/emboss_pipeline_test: emboss_pipeline_test.c $(PIPELINE_SRCS) emboss_pipeline.h emboss_job.h \
		../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_pipeline_test.c $(PIPELINE_SRCS)

$(OUT)/emboss_link_test: emboss_link_test.c $(LINK_SRCS) emboss_radio.h emboss_spider.h \
		../shared/embosser_link.h ../shared/protocol.h \
		../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_link_test.c $(LINK_SRCS)

$(OUT)/emboss_steps_test: emboss_steps_test.c $(STEPS_SRCS) emboss_steps.h emboss_pipeline.h \
		emboss_radio.h emboss_spider.h emboss_job.h \
		../shared/embosser_link.h ../shared/protocol.h ../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_steps_test.c $(STEPS_SRCS)

$(OUT)/emboss_cycle_test: emboss_cycle_test.c $(CYCLE_SRCS) emboss_cycle.h emboss_steps.h \
		emboss_pipeline.h emboss_job.h ../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_cycle_test.c $(CYCLE_SRCS)

$(OUT)/emboss_machine_test: emboss_machine_test.c emboss_sim.c $(MACHINE_SRCS) $(wildcard *.h ../shared/*.h)
	$(CC) $(CFLAGS) -O2 $(CPPFLAGS) -o $@ emboss_machine_test.c emboss_sim.c $(MACHINE_SRCS) -lm

$(OUT)/emboss_bench_test: emboss_bench_test.c $(BENCH_SRCS) $(wildcard *.h ../shared/*.h)
	$(CC) $(CFLAGS) -O2 $(CPPFLAGS) -o $@ emboss_bench_test.c $(BENCH_SRCS) -lm

$(OUT)/emboss_station_test: emboss_station_test.c emboss_sim.c $(STATION_SRCS) $(wildcard *.h ../shared/*.h)
	$(CC) $(CFLAGS) -O2 $(CPPFLAGS) -o $@ emboss_station_test.c emboss_sim.c $(STATION_SRCS) -lm

$(OUT)/emboss_files_test: emboss_files_test.c $(FILES_SRCS) emboss_inbox.h emboss_spool.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_files_test.c $(FILES_SRCS)

$(OUT)/emboss_wire_test: emboss_wire_test.c emboss_wire.c emboss_tmc2209.c $(wildcard *.h ../shared/*.h)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_wire_test.c emboss_wire.c emboss_tmc2209.c

clean:
	$(MAKE) -C spider clean
	rm -rf esp32/.pio
	rm -rf build
