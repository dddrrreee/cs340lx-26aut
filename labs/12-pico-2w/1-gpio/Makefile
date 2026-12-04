.SUFFIXES:
.DEFAULT_GOAL := run

FLASH_MOUNT := /Volumes/RP2350
# FLASH_MOUNT := /mnt/pico

INSTALL := pi-install
ENGRAVE_UF2 := ../bin/engrave-uf2.macos

COMMON_SRC := gpio.c
COMMON_SRC += ../lib/printk.c
# --- FOR PART 2:
# COMMON_SRC += uart.c
# --- END FOR

CC := riscv64-unknown-elf-gcc
LD = riscv64-unknown-elf-ld
OBJCOPY := riscv64-unknown-elf-objcopy

COMMON_OBJS := $(COMMON_SRC:.c=.o) lib.o 

MEMMAP := ../pico2.ld

HEADERS := ../lib/rp2350.h ../lib/support.h ../lib/bit-support.h
LIBPATH := ../libgcc-riscv64-elf-15.1.0

CFLAGS := -march=rv32ima_zicsr -mabi=ilp32 -c -std=gnu23 -O2 -ffreestanding -nostdlib -I../lib
LDFLAGS := -melf32lriscv -T$(MEMMAP) --gc-sections -z noexecstack -flto=thin -static -lgcc -L$(LIBPATH)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@

lib.o: ../lib/core.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@


loopback.elf: loopback.o ../lib/staff-uart.o $(COMMON_OBJS) | $(MEMMAP)
	$(LD) $(LDFLAGS) $^ -o $@

%.bin: %.elf
	$(OBJCOPY) $< -O binary $@

# Indicate to make that `clean` is not an actual file on the FS
.PHONY: clean
clean:
	rm -f loopback.{o,elf,bin} lib.o $(COMMON_OBJS) 
# IF YOU WANT MULTIPLE FILES, DO {file1, file2, ..., filen}.{o,elf,bin}
.PHONY: loopback 

loopback: loopback.bin
	$(INSTALL) $<

run:
	make loopback 
