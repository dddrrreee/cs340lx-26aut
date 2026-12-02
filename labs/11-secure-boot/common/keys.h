#ifndef SECURE_BOOT_KEYS_H
#define SECURE_BOOT_KEYS_H

#include <stdint.h>

enum {
    OTP_FIRST_ROW = 8,
    OTP_LAST_ROW = 66,
    OTP_ROW_COUNT = OTP_LAST_ROW - OTP_FIRST_ROW + 1,
    KEY_BYTES = 16,
    ROM_KEY_WORDS = 4,
    ROM_KEY_ROWS = 9,
};

#define OTP_ROW(rows, row) ((rows)[(row) - OTP_FIRST_ROW])

struct key_plan {
    uint32_t initial_rows[OTP_ROW_COUNT];
    uint32_t final_rows[OTP_ROW_COUNT];
    uint8_t rom_key[KEY_BYTES];
    uint8_t firmware_key[KEY_BYTES];
};

/* XOR the Hamming positions selected by the 128 data bits. */
unsigned rom_hamming_parity(const uint32_t data[ROM_KEY_WORDS]);

/* Decode OTP19-27 exactly as the BCM2835 boot ROM does. */
void decode_rom_key(const uint32_t rows[ROM_KEY_ROWS], int skip_correction,
                    uint8_t key[KEY_BYTES]);

/*
 * Find independent changes that touch only clear data bits and leave the
 * Hamming parity unchanged. Each returned row is one 128-bit change mask.
 */
unsigned rom_change_basis(const uint32_t occupied[ROM_KEY_WORDS],
                          uint32_t basis[128][ROM_KEY_WORDS]);

/* Return NULL for a valid plan, otherwise a description of the first error. */
const char *validate_key_plan(const struct key_plan *plan);

/* Implemented in code/check1/keygen.c. */
int plan_key_change(const uint32_t initial_rows[OTP_ROW_COUNT],
                    struct key_plan *plan);

#endif
