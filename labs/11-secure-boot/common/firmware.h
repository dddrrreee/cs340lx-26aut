#ifndef SECURE_BOOT_FIRMWARE_H
#define SECURE_BOOT_FIRMWARE_H

#include "keys.h"
#include "rpi.h"

void firmware_connect(void);
uint32_t firmware_read_otp(unsigned row);
void firmware_read_all_otp(uint32_t rows[OTP_ROW_COUNT]);
void firmware_program_otp(unsigned first_row, unsigned row_count,
                          const uint32_t *increments);
void firmware_enable_authentication(void);
void wait_for_uart_token(const char *token);

void otp_fail(const char *reason) __attribute__((noreturn));
void otp_stop(void) __attribute__((noreturn));

#endif
