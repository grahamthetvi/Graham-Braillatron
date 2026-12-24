# Firmware for the FYSETC Spider V2.3. Needs gcc-arm-none-eabi.
#
#   make bench   typed commands for loose motors. Start here.
#   make slow    the embosser at half speed
#   make fast    the embosser at its design speed
#
# Each makes build/<name>/firmware.bin, for the Spider's SD card.
CROSS ?= arm-none-eabi-
CC := $(CROSS)gcc
CPU := -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16
CFLAGS := -std=gnu11 -O2 -g -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
	-fno-math-errno -Wdouble-promotion
CPPFLAGS := -I. -I.. -I../../shared
LDFLAGS := -T spider.ld -nostartfiles -specs=nano.specs -specs=nosys.specs \
	-Wl,--gc-sections -Wl,--fatal-warnings

SRCS := board.c $(addprefix ../,emboss_machine.c emboss_bench.c emboss_motion.c emboss_tmc2209.c \
	emboss_cycle.c emboss_steps.c emboss_pipeline.c emboss_job.c emboss_spider.c) \
	../../shared/embosser_link.c ../../shared/protocol.c
HDRS := stm32f446.h $(wildcard ../*.h ../../shared/*.h)

.PHONY: all bench slow fast clean check-registers
all: bench slow fast
bench slow fast: %: build/%/firmware.bin

build/bench/firmware.elf: SPEED := -DEMBOSS_BENCH
build/fast/firmware.elf: SPEED := -DEMBOSS_FULL_SPEED

build/%/firmware.elf: $(SRCS) $(HDRS) spider.ld Makefile
	@mkdir -p $(@D)
	$(CC) $(CPU) $(CFLAGS) $(CPPFLAGS) $(SPEED) $(LDFLAGS) -o $@ $(SRCS) -lm
	$(CROSS)size $@

build/%/firmware.bin: build/%/firmware.elf
	$(CROSS)objcopy -O binary $< $@

# Compares stm32f446.h with ST's header. Give the folder that holds stm32f446xx.h
# and the CMSIS core headers: make check-registers CMSIS=/path
check-registers:
	$(CC) $(CPU) -std=gnu11 -fsyntax-only -I. -I$(CMSIS) check_registers.c

clean:
	rm -rf build

.SECONDARY:
