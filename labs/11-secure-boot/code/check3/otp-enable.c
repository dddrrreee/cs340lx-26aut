#include "firmware.h"
#include "key-plan.h"

/*
 * CHECKPOINT 3: enable boot authentication.
 *
 * Run only after both keys have been programmed and the
 * signed SD card has successfully booted.
 *
 * Verify the OTP rows, wait for UART confirmation, and
 * permanently enable authentication by setting bit 0
 * in OTP17 and OTP18.
 */

static void verify_rows(const uint32_t *expected) {
    uint32_t actual[OTP_ROW_COUNT];

    firmware_read_all_otp(actual);

    for (unsigned i = 0; i < OTP_ROW_COUNT; i++)
        if (actual[i] != expected[i])
            otp_fail("OTP verification failed");
}

void notmain(void) {
    firmware_connect();

    const char *error = validate_key_plan(&planned);
    if (error)
        otp_fail(error);

    verify_rows(planned.final_rows);

    printk("OTP ENABLE READY\n");
    printk("Send ENABLE-OTP17-18-BIT0 to continue\n");
    wait_for_uart_token("ENABLE-OTP17-18-BIT0\n");

    verify_rows(planned.final_rows);

    uint32_t expected[OTP_ROW_COUNT];

    for (unsigned i = 0; i < OTP_ROW_COUNT; i++)
        expected[i] = planned.final_rows[i];

    OTP_ROW(expected, 17) |= 1u;
    OTP_ROW(expected, 18) |= 1u;

    firmware_enable_authentication();
    verify_rows(expected);
    verify_rows(expected);

    printk("OTP ENABLE COMMITTED\n");
    printk("Authentication enabled. Power-cycle the Pi.\n");
    otp_stop();
}
