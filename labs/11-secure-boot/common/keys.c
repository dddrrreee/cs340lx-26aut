#include "keys.h"

#include <stddef.h>
#include <string.h>

static int is_hamming_parity_position(unsigned position) {
    return position && !(position & (position - 1));
}

unsigned rom_hamming_parity(const uint32_t data[ROM_KEY_WORDS]) {
    unsigned data_bit = 0;
    unsigned parity = 0;

    for (unsigned position = 1; position <= 136; position++) {
        if (is_hamming_parity_position(position))
            continue;

        if ((data[data_bit / 32] >> (data_bit % 32)) & 1u)
            parity ^= position;
        data_bit++;
    }
    return parity;
}

void decode_rom_key(const uint32_t rows[ROM_KEY_ROWS], int skip_correction,
                    uint8_t key[KEY_BYTES]) {
    uint32_t data[ROM_KEY_WORDS];

    for (unsigned i = 0; i < ROM_KEY_WORDS; i++)
        data[i] = rows[i] | rows[i + ROM_KEY_WORDS];

    if (!skip_correction) {
        unsigned stored_parity = (rows[8] | (rows[8] >> 8)) & 0xffu;
        unsigned syndrome = rom_hamming_parity(data) ^ stored_parity;
        unsigned data_bit = 0;

        for (unsigned position = 1; position <= 136; position++) {
            if (is_hamming_parity_position(position))
                continue;

            if (position == syndrome)
                data[data_bit / 32] ^= 1u << (data_bit % 32);
            data_bit++;
        }
    }

    for (unsigned i = 0; i < KEY_BYTES; i++)
        key[i] = (uint8_t)(data[i / 4] >> (8 * (i % 4)));
}

unsigned rom_change_basis(const uint32_t occupied[ROM_KEY_WORDS],
                          uint32_t basis[128][ROM_KEY_WORDS]) {
    unsigned pivot_columns[8] = {0};
    uint32_t pivot_masks[8][ROM_KEY_WORDS] = {{0}};
    unsigned basis_count = 0;
    unsigned data_bit = 0;

    for (unsigned position = 1; position <= 136; position++) {
        if (is_hamming_parity_position(position))
            continue;

        unsigned bit = data_bit++;
        if ((occupied[bit / 32] >> (bit % 32)) & 1u)
            continue;

        unsigned column = position;
        uint32_t mask[ROM_KEY_WORDS] = {0};
        mask[bit / 32] = 1u << (bit % 32);

        for (int pivot = 7; pivot >= 0; pivot--) {
            if (!(column & (1u << pivot)))
                continue;

            if (!pivot_columns[pivot]) {
                pivot_columns[pivot] = column;
                memcpy(pivot_masks[pivot], mask, sizeof mask);
                break;
            }

            column ^= pivot_columns[pivot];
            for (unsigned word = 0; word < ROM_KEY_WORDS; word++)
                mask[word] ^= pivot_masks[pivot][word];
        }

        if (!column)
            memcpy(basis[basis_count++], mask, sizeof mask);
    }

    return basis_count;
}

const char *validate_key_plan(const struct key_plan *plan) {
    const uint32_t *initial = plan->initial_rows;
    const uint32_t *final = plan->final_rows;

    if ((OTP_ROW(initial, 30) & 0x00ffffffu) != 0x9000c1u)
        return "board is not an original Pi Zero W";
    if ((OTP_ROW(initial, 17) | OTP_ROW(initial, 18)) & 1u)
        return "boot authentication is already enabled";
    if (OTP_ROW(initial, 30) & (1u << 30))
        return "OTP programming is disabled";
    if (OTP_ROW(initial, 32) & (1u << 6))
        return "firmware policy disables writes to OTP36-39";

    for (unsigned row = OTP_FIRST_ROW; row <= OTP_LAST_ROW; row++) {
        uint32_t before = OTP_ROW(initial, row);
        uint32_t after = OTP_ROW(final, row);

        if (before & ~after)
            return "plan clears an OTP bit";
        if (!((row >= 19 && row <= 26) || (row >= 36 && row <= 39)) &&
            before != after)
            return "plan changes a row outside the two keys";
    }

    uint32_t rom_change[ROM_KEY_WORDS];
    uint32_t any_rom_change = 0;
    for (unsigned i = 0; i < ROM_KEY_WORDS; i++) {
        uint32_t primary_change =
            OTP_ROW(initial, 19 + i) ^ OTP_ROW(final, 19 + i);
        uint32_t backup_change =
            OTP_ROW(initial, 23 + i) ^ OTP_ROW(final, 23 + i);
        uint32_t occupied =
            OTP_ROW(initial, 19 + i) | OTP_ROW(initial, 23 + i);

        rom_change[i] = primary_change;
        if (primary_change != backup_change)
            return "ROM key copies have different changes";
        if (primary_change & occupied)
            return "ROM key change reuses a programmed bit";

        any_rom_change |= primary_change;
        if (OTP_ROW(initial, 36 + i))
            return "OTP36-39 must be blank at the start of the lab";
    }

    if (!any_rom_change)
        return "ROM key is unchanged";
    if (rom_hamming_parity(rom_change))
        return "ROM key change alters the Hamming parity";

    int skip_correction =
        !!((OTP_ROW(initial, 17) | OTP_ROW(initial, 18)) & (1u << 2));
    uint8_t decoded_rom_key[KEY_BYTES];
    decode_rom_key(&OTP_ROW(final, 19), skip_correction, decoded_rom_key);
    if (memcmp(decoded_rom_key, plan->rom_key, KEY_BYTES))
        return "recorded ROM key does not match the final rows";

    uint8_t decoded_firmware_key[KEY_BYTES];
    unsigned any_firmware_key_bit = 0;
    for (unsigned i = 0; i < KEY_BYTES; i++) {
        decoded_firmware_key[i] =
            (uint8_t)(OTP_ROW(final, 36 + i / 4) >> (8 * (i % 4)));
        any_firmware_key_bit |= decoded_firmware_key[i];
    }

    if (!any_firmware_key_bit)
        return "firmware key is all zero";
    if (memcmp(decoded_firmware_key, plan->firmware_key, KEY_BYTES))
        return "recorded firmware key does not match OTP36-39";
    if (!memcmp(plan->rom_key, plan->firmware_key, KEY_BYTES))
        return "ROM and firmware keys must differ";

    return NULL;
}
