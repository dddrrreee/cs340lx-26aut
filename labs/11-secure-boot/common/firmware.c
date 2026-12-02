#include "firmware.h"
#include "firmware-guard.h"

/*
 * Calls into the exact start_cd.elf in boot/. Before using a firmware routine,
 * firmware_connect() checks the board, firmware revision, memory layout, and
 * the routine's instruction bytes.
 */

enum {
    MAILBOX_READ = 0x2000b880,
    MAILBOX_READ_STATUS = 0x2000b898,
    MAILBOX_WRITE = 0x2000b8a0,
    MAILBOX_WRITE_STATUS = 0x2000b8b8,
    MAILBOX_FULL = 1u << 31,
    MAILBOX_EMPTY = 1u << 30,
    PROPERTY_CHANNEL = 8,
    PROPERTY_RESPONSE = 0x80000000,
    EXECUTE_CODE_TAG = 0x30010,
    ENABLE_AUTH_TAG = 0x38021,
    MAILBOX_TIMEOUT_USEC = 5000000,
    TOKEN_TIMEOUT_USEC = 60000000,
};

static volatile uint32_t message[16] __attribute__((aligned(32)));
static volatile uint32_t copied_code[32] __attribute__((aligned(32)));
static uint32_t firmware_relocation;

/* Tiny VideoCore helpers, encoded as instruction bytes. */
static const unsigned char copy_vpu_code[] __attribute__((aligned(32))) = {
    2, 106, 8, 24, 19, 8, 3, 9, 65, 98,
    64, 98, 66, 102, 2, 106, 250, 24, 90, 0,
};
static const unsigned char return_r24_vpu_code[]
    __attribute__((aligned(32))) = {0, 192, 24, 7, 90, 0};
static const unsigned char return_r3_vpu_code[]
    __attribute__((aligned(32))) = {67, 0};

void otp_stop(void) {
    printk("DONE!!!\n");
    uart_flush_tx();
    for (;;)
        asm volatile("nop");
}

void otp_fail(const char *reason) {
    printk("OTP FAIL: %s\n", reason);
    otp_stop();
}

static uint32_t gpu_bus_address(const volatile void *pointer) {
    return (uint32_t)pointer | 0x40000000u;
}

static int timeout_reached(uint32_t start, uint32_t timeout_usec) {
    return (uint32_t)(timer_get_usec() - start) >= timeout_usec;
}

static void clear_message(void) {
    for (unsigned i = 0; i < 16; i++)
        message[i] = 0;
}

static void mailbox_call(unsigned tag, unsigned response_bytes) {
    uint32_t request =
        gpu_bus_address(message) | PROPERTY_CHANNEL;
    uint32_t start = timer_get_usec();

    gcc_mb();
    dev_barrier();
    while (GET32(MAILBOX_WRITE_STATUS) & MAILBOX_FULL)
        if (timeout_reached(start, MAILBOX_TIMEOUT_USEC))
            otp_fail("mailbox write timed out");

    PUT32(MAILBOX_WRITE, request);
    dev_barrier();
    start = timer_get_usec();

    for (;;) {
        if (timeout_reached(start, MAILBOX_TIMEOUT_USEC))
            otp_fail("mailbox response timed out");
        if (GET32(MAILBOX_READ_STATUS) & MAILBOX_EMPTY)
            continue;
        if (GET32(MAILBOX_READ) == request)
            break;
    }

    dev_barrier();
    gcc_mb();
    if (message[1] != PROPERTY_RESPONSE || message[2] != tag ||
        message[4] != (PROPERTY_RESPONSE | response_bytes))
        otp_fail("mailbox returned an invalid response");
}

static uint32_t execute_vpu(uint32_t entry, uint32_t r0, uint32_t r1,
                            uint32_t r2, uint32_t r3) {
    if (entry & 3u)
        otp_fail("VideoCore entry point is not word-aligned");

    clear_message();
    message[0] = 52;
    message[2] = EXECUTE_CODE_TAG;
    message[3] = 28;
    message[4] = 28;
    message[5] = entry;
    message[6] = r0;
    message[7] = r1;
    message[8] = r2;
    message[9] = r3;
    mailbox_call(EXECUTE_CODE_TAG, 4);
    return message[5];
}

static uint32_t read_property_u32(unsigned tag) {
    clear_message();
    message[0] = 28;
    message[2] = tag;
    message[3] = 4;
    mailbox_call(tag, 4);
    return message[5];
}

static void require_firmware_bytes(uint32_t linked_address,
                                   const unsigned char *expected,
                                   unsigned size) {
    if (size > sizeof copied_code || (size & 3u))
        otp_fail("invalid firmware-byte check");

    for (unsigned i = 0; i < size / 4; i++)
        copied_code[i] = 0xaaaaaaaau;

    uint32_t destination = gpu_bus_address(copied_code);
    uint32_t end = execute_vpu(gpu_bus_address(copy_vpu_code), destination,
                               linked_address + firmware_relocation, size, 0);
    if (end != destination + size)
        otp_fail("could not copy firmware bytes");

    const volatile unsigned char *actual =
        (const volatile unsigned char *)copied_code;
    for (unsigned i = 0; i < size; i++)
        if (actual[i] != expected[i])
            otp_fail("firmware instructions do not match this lab");
}

void firmware_connect(void) {
    uint32_t arm_control;
    asm volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(arm_control));
    if (arm_control & ((1u << 0) | (1u << 2) | (1u << 12)))
        otp_fail("ARM MMU or caches are enabled");

    if (read_property_u32(1) != 0x61fd17f9)
        otp_fail("wrong start_cd.elf revision");
    if ((read_property_u32(0x10002) & 0x00ffffffu) != 0x9000c1u)
        otp_fail("board is not an original Pi Zero W");

    clear_message();
    message[0] = 32;
    message[2] = 0x10006;
    message[3] = 8;
    mailbox_call(0x10006, 8);
    if (message[5] != 0x1f000000u || message[6] != 0x01000000u)
        otp_fail("GPU memory layout does not match gpu_mem=16");

    uint32_t runtime_r24 =
        execute_vpu(gpu_bus_address(return_r24_vpu_code), 0, 0, 0, 0);
    firmware_relocation = runtime_r24 - 0x0fab2220u;

    require_firmware_bytes(READER_LINKED_VA, reader_expected,
                           sizeof reader_expected);
    require_firmware_bytes(WRITER_LINKED_VA, writer_expected,
                           sizeof writer_expected);
    require_firmware_bytes(ENABLE_LINKED_VA, enable_expected,
                           sizeof enable_expected);

    if ((firmware_read_otp(30) & 0x00ffffffu) != 0x9000c1u)
        otp_fail("raw OTP board revision does not match");

    printk("OTP IDENTITY PASS firmware=61fd17f9 board=009000c1\n");
}

uint32_t firmware_read_otp(unsigned row) {
    if (row < OTP_FIRST_ROW || row > OTP_LAST_ROW)
        otp_fail("OTP read is outside rows 8-66");

    return execute_vpu(READER_LINKED_VA + firmware_relocation, row, 0, 0, 0);
}

void firmware_read_all_otp(uint32_t rows[OTP_ROW_COUNT]) {
    /*
     * The firmware reader caches a 16-row block. Reading the last row first
     * evicts the key rows before each full pass.
     */
    (void)firmware_read_otp(OTP_LAST_ROW);
    for (unsigned row = OTP_FIRST_ROW; row <= OTP_LAST_ROW; row++)
        OTP_ROW(rows, row) = firmware_read_otp(row);
}

void firmware_program_otp(unsigned first_row, unsigned row_count,
                          const uint32_t *increments) {
    int rom_key_write = first_row == 19 && row_count == 8;
    int firmware_key_write = first_row == 36 && row_count == 4;
    if (!rom_key_write && !firmware_key_write)
        otp_fail("OTP write is outside the two key ranges");

    uint32_t words[8] __attribute__((aligned(32))) = {0};
    for (unsigned i = 0; i < row_count; i++)
        words[i] = increments[i];

    gcc_mb();
    dev_barrier();
    uint32_t status =
        execute_vpu(gpu_bus_address(return_r3_vpu_code),
                    gpu_bus_address(words), first_row, row_count,
                    WRITER_ENTRY_LINKED_VA + firmware_relocation);
    if (status)
        otp_fail("OTP writer reported failure");

    for (unsigned i = 0; i < 8; i++)
        words[i] = 0;
}

void firmware_enable_authentication(void) {
    clear_message();
    message[0] = 32;
    message[2] = ENABLE_AUTH_TAG;
    message[3] = 8;
    message[4] = 8;
    message[5] = 0xbabeface;
    message[6] = 0xaa995566;
    mailbox_call(ENABLE_AUTH_TAG, 4);
}

void wait_for_uart_token(const char *token) {
    uint32_t start = timer_get_usec();
    uart_flush_tx();

    for (unsigned i = 0; token[i];) {
        if (timeout_reached(start, TOKEN_TIMEOUT_USEC))
            otp_fail("authorization token timed out");
        if (!uart_has_data())
            continue;
        if (uart_get8() != (unsigned char)token[i])
            otp_fail("authorization token did not match");
        i++;
    }
}
