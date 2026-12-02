#include "lab.h"

#include <string.h>

/*
 * CHECKPOINT 1: plan the two keys.
 *
 * Remember that the OTP can only change a bit from 0 to 1. The ROM reconstructs the effective
 * 128-bit key from three groups of rows:
 *
 *   - OTP19-22 and OTP23-26 contain two "copies" of the key data (technically don't need to be equal but is often in practice).
 *   - The ROM ORs each word in the first copy with the matching word in the
 *     second copy.
 *   - OTP27 contains the Hamming parity bits for the result.
 *
 * We will not touch OTP27 at all so our updated keys must match the earlier parity.
 * A valid key change will therefore set the
 * same bits in both copies, set only bits that are 0 in both copies, and have
 * rom_hamming_parity(change) == 0.
 *
 * rom_change_basis() is a handy function which returns independent masks that satisfy all three
 * conditions. All we need to do is select a random, nonempty combination of the masks (draw the
 * selection bits with random_bytes()) Also for those who care, the number of functions returned
 * there is approx the number of bits of security we get from this setup.
 *
 * Basically, you need to fill plan as follows:
 *
 *   1. Apply the selected change to OTP19-26 in final_rows.
 *   2. Decode the resulting ROM key with decode_rom_key(). Bit 2 in OTP17/18
 *      determines whether the ROM skips Hamming correction.
 *   3. Generate a separate, nonzero 16-byte firmware key and store it as four
 *      little-endian words in OTP36-39.
 *
 * Please keep initial_rows and final_rows equal in every other row, including OTP27
 * and the bits in OTP17/18 that enable authentication.
 */
int plan_key_change(const uint32_t initial_rows[OTP_ROW_COUNT],
                    struct key_plan *plan) {
    memset(plan, 0, sizeof *plan);
    memcpy(plan->initial_rows, initial_rows, sizeof plan->initial_rows);
    memcpy(plan->final_rows, initial_rows, sizeof plan->final_rows);

    /* TODO: construct the plan described above. Return 1 for a complete plan.
     * Return 0 if no nonempty parity-preserving ROM-key change is possible.
     */
    return 0;
}
