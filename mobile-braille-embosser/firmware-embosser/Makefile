# Host build of the embosser pipeline and the ESP32-S3 / Spider link.
# No ESP32 core and no stepper board.
CC := gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror
CPPFLAGS += -I../shared

PIPELINE_SRCS := emboss_pipeline.c emboss_job.c
LINK_SRCS := $(PIPELINE_SRCS) emboss_radio.c emboss_spider.c \
	../shared/embosser_link.c ../shared/protocol.c
STEPS_SRCS := emboss_steps.c emboss_pipeline.c emboss_job.c emboss_radio.c emboss_spider.c \
	../shared/embosser_link.c ../shared/protocol.c

CYCLE_SRCS := emboss_cycle.c emboss_steps.c $(PIPELINE_SRCS)

.PHONY: check clean

check: emboss_pipeline_test emboss_link_test emboss_steps_test emboss_cycle_test
	./emboss_pipeline_test
	./emboss_link_test
	./emboss_steps_test
	./emboss_cycle_test

emboss_pipeline_test: emboss_pipeline_test.c $(PIPELINE_SRCS) emboss_pipeline.h emboss_job.h \
		../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_pipeline_test.c $(PIPELINE_SRCS)

emboss_link_test: emboss_link_test.c $(LINK_SRCS) emboss_radio.h emboss_spider.h \
		../shared/embosser_link.h ../shared/protocol.h \
		../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_link_test.c $(LINK_SRCS)

emboss_steps_test: emboss_steps_test.c $(STEPS_SRCS) emboss_steps.h emboss_pipeline.h \
		emboss_radio.h emboss_spider.h emboss_job.h \
		../shared/embosser_link.h ../shared/protocol.h ../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_steps_test.c $(STEPS_SRCS)

emboss_cycle_test: emboss_cycle_test.c $(CYCLE_SRCS) emboss_cycle.h emboss_steps.h \
		emboss_pipeline.h emboss_job.h ../shared/print_contract.h ../shared/embosser_head.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ emboss_cycle_test.c $(CYCLE_SRCS)

clean:
	rm -f emboss_pipeline_test emboss_link_test emboss_steps_test emboss_cycle_test
