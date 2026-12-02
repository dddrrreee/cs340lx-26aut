#include "lab.h"

#include <string.h>

/* (CS155 flashbacks for those we have taken it)
 * CHECKPOINT 2: patch the firmware's factory-key check.
 *
 * At this point, the mask ROM itself accepts the changed ROM key. But start_cd.elf also
 * compares the OTP key with factory values. The caller treats a nonzero return
 * from the function at file offset 0x238ac as success:
 *
 *   caller:
 *     0x1809a: 9080 5c09       bl 0x238ac
 *     0x1809e: 8100 c007       addcmpbne r0, 0, 0, 0x180ac
 *     0x180a2: b000 0044       mov r0, 0x44
 *     0x180a6: 9fff 6245       bl 0x4530
 *     0x180aa: 1f7c            b 0x180a2
 *
 *   entry of the original function:
 *     0x238ac: 03a2            stm r6-r8, lr, (--sp)
 *     0x238ae: 1799            add sp, 0xfffffff0
 *
 *   instructions elsewhere in the function:
 *     0x239ec: 6010            mov r0, 1
 *     0x23a04: 6000            mov r0, 0
 *     0x23a06: 005a            b r26
 *
 * Each 16-bit word is stored little-endian in the file. Replace the first
 * four bytes (two instructions) with an instruction that sets r0 to 1 and
 * a return through r26, before the function changes the stack.
 */
int patch_start_firmware(uint8_t *data, size_t size) {
    // The offsets and wrapper's output hash require the exact lab firmware.
    if (!firmware_hash_matches(START_FILE, 0, data, size))
        return 0;

    /* TODO: write the two little-endian instructions at offset 0x238ac.
     * Change no other byte, then return 1.
     */
    return 0;
}
