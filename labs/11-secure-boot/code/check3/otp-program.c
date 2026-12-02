#include "firmware.h"
#include "key-plan.h"

#ifndef OTP_COMMIT
#define OTP_COMMIT 0
#endif

static void verify_rows(const uint32_t *expected) {
    uint32_t actual[OTP_ROW_COUNT];

    firmware_read_all_otp(actual);

    for (unsigned i = 0; i < OTP_ROW_COUNT; i++)
        if (actual[i] != expected[i])
            otp_fail("OTP verification failed");
}

#if OTP_COMMIT
static void program_rows(unsigned first, unsigned count,
                         uint32_t *expected) {
    uint32_t increments[8] = {0};

    for (unsigned i = 0; i < count; i++) {
        unsigned row = first + i;

        uint32_t old = OTP_ROW(expected, row);
        uint32_t new = OTP_ROW(planned.final_rows, row);

        increments[i] = old ^ new;
        OTP_ROW(expected, row) = new;
    }

    firmware_program_otp(first, count, increments);
    verify_rows(expected);
    verify_rows(expected);
}
#endif

void notmain(void) {
    firmware_connect();

    const char *error = validate_key_plan(&planned);
    if (error)
        otp_fail(error);

    verify_rows(planned.initial_rows);
    printk("OTP PROGRAM PREFLIGHT PASS\n");

#if OTP_COMMIT
    printk("OTP PROGRAM READY\n");
    printk("Send PROGRAM-OTP-KEYS to continue\n");
    wait_for_uart_token("PROGRAM-OTP-KEYS\n");

    verify_rows(planned.initial_rows);

    uint32_t expected[OTP_ROW_COUNT];

    for (unsigned i = 0; i < OTP_ROW_COUNT; i++)
        expected[i] = planned.initial_rows[i];

    program_rows(36, 4, expected);
    program_rows(19, 8, expected);

    printk("OTP PROGRAM COMMITTED\n");
#else
    printk("OTP PROGRAM DRY-RUN\n");
#endif

    otp_stop();
}
