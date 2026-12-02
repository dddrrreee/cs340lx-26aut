#include "firmware.h"

/*
 * CHECKPOINT 1: read OTP with the same identity checks and mailbox timeouts
 * as provisioning. Boot the exact firmware and config in boot/ first.
 * The two complete passes also evict the firmware's cached OTP block.
 * Print nothing secret until both snapshots agree.
 */
void notmain(void) {
    uint32_t first[OTP_ROW_COUNT], second[OTP_ROW_COUNT];
    firmware_connect();
    firmware_read_all_otp(first);
    firmware_read_all_otp(second);

    for (unsigned i = 0; i < OTP_ROW_COUNT; i++)
        if (first[i] != second[i])
            otp_fail("OTP dump readback differs");

    for (unsigned row = OTP_FIRST_ROW; row <= OTP_LAST_ROW; row++)
        printk("%u: %08x\n", row, OTP_ROW(first, row));

    otp_stop();
}
