.SUFFIXES:
.DEFAULT_GOAL := run

FLASH_MOUNT := /Volumes/RP2350
# FLASH_MOUNT := /mnt/pico

INSTALL := pi-install
ENGRAVE_UF2 := ../../../bin/engrave-uf2.macos

COMMON_SRC := ../../../lib/gpio.c
COMMON_SRC += ../../../lib/printk.c
COMMON_SRC += ../../pio.c

CC := riscv64-unknown-elf-gcc
LD = riscv64-unknown-elf-ld
OBJCOPY := riscv64-unknown-elf-objcopy

COMMON_OBJS := $(COMMON_SRC:.c=.o) lib.o

MEMMAP := ../../../pico2.ld

HEADERS := ../../../lib/rp2350.h ../../../lib/support.h ../../../lib/bit-support.h ../../pio.h ../../3-jit-pio/jit-pio.h
LIBPATH := ../../../libgcc-riscv64-elf-15.1.0

CFLAGS := -march=rv32ima_zicsr -mabi=ilp32 -c -std=gnu23 -O2 -ffreestanding -nostdlib -I../../../lib -I../.. -I../../3-jit-pio
LDFLAGS := -melf32lriscv -T$(MEMMAP) --gc-sections -z noexecstack -flto=thin -static -lgcc -L$(LIBPATH)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@

lib.o: ../../../lib/core.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@

uart-tx-rx.elf: uart-tx-rx.o ../../../lib/staff-uart.o $(COMMON_OBJS) | $(MEMMAP)
	$(LD) $(LDFLAGS) $^ -o $@

%.bin: %.elf
	$(OBJCOPY) $< -O binary $@

.PHONY: clean
clean:
	rm -f uart-tx-rx.{o,elf,bin} lib.o $(COMMON_OBJS)

.PHONY: uart-tx-rx run
uart-tx-rx: uart-tx-rx.bin
	$(INSTALL) $<

run:
	make uart-tx-rx
