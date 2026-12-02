HOST_CC ?= cc
CROSS_COMPILE ?= arm-none-eabi-
COURSE_LIBPI ?= ../../libpi

.DEFAULT_GOAL := all

BUILD := code/build
PLAN ?= code/private/plan

ARM_CC := $(CROSS_COMPILE)gcc
ARM_OBJCOPY := $(CROSS_COMPILE)objcopy

HOST_FLAGS := -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -O2 -Icommon
ARM_FLAGS := -Wall -Wextra -Werror -O2 -ffreestanding -fno-builtin -fno-strict-aliasing -fno-stack-protector -ffunction-sections -fdata-sections -mcpu=arm1176jzf-s -marm -mfloat-abi=soft -Icommon -I$(COURSE_LIBPI)/include -I$(COURSE_LIBPI)/libc
ARM_LINK := $(ARM_CC) $(ARM_FLAGS) -nostdlib -Wl,--gc-sections,-T,$(COURSE_LIBPI)/memmap

HOST_COMMON := common/host.c common/sha256.c
HOST_HEADERS := common/lab.h common/keys.h common/sha1.h common/sha256.h
PLAN_HEADER := $(abspath $(PLAN))/key-plan.h
PRIVATE_PROGRAMS := otp-program-check otp-program-commit otp-enable

.SECONDARY:
.PHONY: all host arm program-check program-commit otp-enable clean FORCE

all: host arm

host: $(BUILD)/keygen $(BUILD)/patch-start $(BUILD)/sign $(BUILD)/corrupt-tag

arm: $(BUILD)/otp-dump.bin $(BUILD)/kernel-a.bin $(BUILD)/kernel-b.bin

$(BUILD):
	mkdir -p $@

$(BUILD)/keygen: code/check1/keygen.c common/keygen-main.c common/keys.c $(HOST_COMMON) $(HOST_HEADERS) | $(BUILD)
	$(HOST_CC) $(HOST_FLAGS) $(filter %.c,$^) -o $@

$(BUILD)/patch-start: code/check2/patch-start.c common/patch-start-main.c $(HOST_COMMON) $(HOST_HEADERS) | $(BUILD)
	$(HOST_CC) $(HOST_FLAGS) $(filter %.c,$^) -o $@

$(BUILD)/sign: code/check3/sign.c common/sign-main.c common/sha1.c $(HOST_COMMON) $(HOST_HEADERS) | $(BUILD)
	$(HOST_CC) $(HOST_FLAGS) $(filter %.c,$^) -o $@

$(BUILD)/corrupt-tag: code/check4/corrupt-tag.c $(HOST_COMMON) $(HOST_HEADERS) | $(BUILD)
	$(HOST_CC) $(HOST_FLAGS) $(filter %.c,$^) -o $@

$(BUILD)/firmware.o: common/firmware.c | $(BUILD)
	$(ARM_CC) $(ARM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/otp-dump.o: code/check1/otp-dump.c | $(BUILD)
	$(ARM_CC) $(ARM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/kernel-a.o: code/check4/kernel.c | $(BUILD)
	$(ARM_CC) $(ARM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/kernel-b.o: code/check4/kernel.c | $(BUILD)
	$(ARM_CC) $(ARM_FLAGS) -MMD -MP '-DKERNEL_MARKER="KERNEL B EXECUTED"' -c $< -o $@

$(BUILD)/otp-dump.elf: $(BUILD)/otp-dump.o $(BUILD)/firmware.o $(COURSE_LIBPI)/staff-start.o $(COURSE_LIBPI)/libpi.a $(COURSE_LIBPI)/memmap
	$(ARM_LINK) $(COURSE_LIBPI)/staff-start.o $(BUILD)/otp-dump.o $(BUILD)/firmware.o $(COURSE_LIBPI)/libpi.a -lgcc -o $@

$(BUILD)/%.elf: $(BUILD)/%.o $(COURSE_LIBPI)/staff-start.o $(COURSE_LIBPI)/libpi.a $(COURSE_LIBPI)/memmap
	$(ARM_LINK) $(COURSE_LIBPI)/staff-start.o $< $(COURSE_LIBPI)/libpi.a -lgcc -o $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(ARM_OBJCOPY) -O binary $< $@

# These targets embed key-plan.h in an ARM binary. The default make skips them.
$(BUILD)/private:
	mkdir -p $@
	chmod 700 $@

$(BUILD)/private/firmware.o: common/firmware.c common/firmware.h common/firmware-guard.h | $(BUILD)/private
	umask 077; $(ARM_CC) $(ARM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/private/keys.o: common/keys.c common/keys.h | $(BUILD)/private
	umask 077; $(ARM_CC) $(ARM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/private/otp-program-check.o: code/check3/otp-program.c $(PLAN_HEADER) common/keys.h common/firmware.h FORCE | $(BUILD)/private
	umask 077; $(ARM_CC) $(ARM_FLAGS) -MMD -MP -I"$(abspath $(PLAN))" -DOTP_COMMIT=0 -c $< -o $@

$(BUILD)/private/otp-program-commit.o: code/check3/otp-program.c $(PLAN_HEADER) common/keys.h common/firmware.h FORCE | $(BUILD)/private
	umask 077; $(ARM_CC) $(ARM_FLAGS) -MMD -MP -I"$(abspath $(PLAN))" -DOTP_COMMIT=1 -c $< -o $@

$(BUILD)/private/otp-enable.o: code/check3/otp-enable.c $(PLAN_HEADER) common/keys.h common/firmware.h FORCE | $(BUILD)/private
	umask 077; $(ARM_CC) $(ARM_FLAGS) -MMD -MP -I"$(abspath $(PLAN))" -c $< -o $@

$(addprefix $(BUILD)/private/,$(addsuffix .elf,$(PRIVATE_PROGRAMS))): $(BUILD)/private/%.elf: $(BUILD)/private/%.o $(BUILD)/private/firmware.o $(BUILD)/private/keys.o $(COURSE_LIBPI)/staff-start.o $(COURSE_LIBPI)/libpi.a $(COURSE_LIBPI)/memmap
	umask 077; $(ARM_LINK) $(COURSE_LIBPI)/staff-start.o $(filter-out $(COURSE_LIBPI)/staff-start.o,$(filter %.o,$^)) $(COURSE_LIBPI)/libpi.a -lgcc -o $@

$(addprefix $(BUILD)/private/,$(addsuffix .bin,$(PRIVATE_PROGRAMS))): $(BUILD)/private/%.bin: $(BUILD)/private/%.elf
	umask 077; $(ARM_OBJCOPY) -O binary $< $@

program-check: $(BUILD)/private/otp-program-check.bin
program-commit: $(BUILD)/private/otp-program-commit.bin
otp-enable: $(BUILD)/private/otp-enable.bin

FORCE:

# Rebuild when recipes/flags or included ARM headers change.
$(addprefix $(BUILD)/,keygen patch-start sign corrupt-tag otp-dump.o kernel-a.o kernel-b.o firmware.o): Makefile
$(addprefix $(BUILD)/private/,firmware.o keys.o otp-program-check.o otp-program-commit.o otp-enable.o): Makefile
-include $(wildcard $(BUILD)/*.d $(BUILD)/private/*.d)

clean:
	rm -rf $(BUILD)
