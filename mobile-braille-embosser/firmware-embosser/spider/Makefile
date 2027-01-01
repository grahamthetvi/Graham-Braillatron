# Firmware for the FYSETC Spider, V3.0 or V2.3. Needs gcc-arm-none-eabi.
#
#   make bench   typed commands for loose motors. Start here.
#   make slow    the embosser at half speed
#   make fast    the embosser at its design speed
#
# Each makes build/v3/<name>/firmware.bin, for the Spider's SD card. For the
# version 2 machine, add EMBOSSER_VERSION=2, which makes build/v2/<name>/.
EMBOSSER_VERSION ?= 3
OUT := build/v$(EMBOSSER_VERSION)
CROSS ?= arm-none-eabi-
CC := $(CROSS)gcc
CPU := -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16
CFLAGS := -std=gnu11 -O2 -g -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
	-fno-math-errno -Wdouble-promotion
CPPFLAGS := -DEMBOSSER_VERSION=$(EMBOSSER_VERSION) -I. -I.. -I../../shared
LDFLAGS := -T spider.ld -nostartfiles -specs=nano.specs -specs=nosys.specs \
	-Wl,--gc-sections -Wl,--fatal-warnings

SRCS := board.c $(addprefix ../,emboss_machine.c emboss_bench.c emboss_motion.c emboss_tmc2209.c emboss_wire.c \
	emboss_cycle.c emboss_steps.c emboss_pipeline.c emboss_job.c emboss_spider.c) \
	../../shared/embosser_link.c ../../shared/protocol.c
HDRS := stm32f446.h $(wildcard ../*.h ../../shared/*.h)

.PHONY: all bench slow fast clean check-registers
all: bench slow fast
bench slow fast: %: $(OUT)/%/firmware.bin

$(OUT)/bench/firmware.elf: SPEED := -DEMBOSS_BENCH
$(OUT)/fast/firmware.elf: SPEED := -DEMBOSS_FULL_SPEED

$(OUT)/%/firmware.elf: $(SRCS) $(HDRS) spider.ld Makefile
	@mkdir -p $(@D)
	$(CC) $(CPU) $(CFLAGS) $(CPPFLAGS) $(SPEED) $(LDFLAGS) -o $@ $(SRCS) -lm
	$(CROSS)size $@

$(OUT)/%/firmware.bin: $(OUT)/%/firmware.elf
	$(CROSS)objcopy -O binary $< $@

# Compares stm32f446.h with ST's header. Give the folder that holds stm32f446xx.h
# and the CMSIS core headers: make check-registers CMSIS=/path
check-registers:
	$(CC) $(CPU) -std=gnu11 -fsyntax-only -I. -I$(CMSIS) check_registers.c

clean:
	rm -rf build

.SECONDARY:
