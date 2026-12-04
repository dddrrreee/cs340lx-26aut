.SUFFIXES:
.DEFAULT_GOAL := run

FLASH_MOUNT := /Volumes/RP2350
# FLASH_MOUNT := /mnt/pico

INSTALL := pi-install
ENGRAVE_UF2 := ../../bin/engrave-uf2.macos

COMMON_SRC := ../../lib/gpio.c
COMMON_SRC += ../../lib/printk.c
COMMON_SRC += ../pio.c

CC := riscv64-unknown-elf-gcc
LD = riscv64-unknown-elf-ld
OBJCOPY := riscv64-unknown-elf-objcopy

COMMON_OBJS := $(COMMON_SRC:.c=.o) lib.o

MEMMAP := ../../pico2.ld

HEADERS := ../../lib/rp2350.h ../../lib/support.h ../../lib/bit-support.h ../pio.h jit-pio.h
LIBPATH := ../../libgcc-riscv64-elf-15.1.0

CFLAGS := -march=rv32ima_zicsr -mabi=ilp32 -c -std=gnu23 -O2 -ffreestanding -nostdlib -I../../lib -I..
LDFLAGS := -melf32lriscv -T$(MEMMAP) --gc-sections -z noexecstack -flto=thin -static -lgcc -L$(LIBPATH)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@

lib.o: ../../lib/core.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@

jit-pio.elf: jit-pio.o ../../lib/staff-uart.o $(COMMON_OBJS) | $(MEMMAP)
	$(LD) $(LDFLAGS) $^ -o $@

%.bin: %.elf
	$(OBJCOPY) $< -O binary $@

.PHONY: clean
clean:
	rm -f jit-pio.{o,elf,bin} lib.o $(COMMON_OBJS)

.PHONY: jit-pio run
jit-pio: jit-pio.bin
	$(INSTALL) $<

run:
	make jit-pio
