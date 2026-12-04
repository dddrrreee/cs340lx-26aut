#include "rp2350.h"
#include "pio.h"
#include "jit-pio.h"

#define PIO_TX_PIN 0
#define PIO_BAUD   115200

static uint16_t addition_program[9];
static uint16_t uart_tx_program[4];

static void emit_programs(void) {
    // TODO: fill addition_program[0..8] using jit-pio.h:
    //   0: pull  block
    //   1: mov   x, ~osr
    //   2: pull  block
    //   3: mov   y, osr
    //   4: jmp   6
    //   5: jmp   x--, 6
    //   6: jmp   y--, 5
    //   7: mov   isr, ~x
    //   8: push  block
    //
    // and uart_tx_program[0..3] (1 optional side-set pin):
    //   0: pull  block  side 1 [7]
    //   1: set   x, 7   side 0 [7]
    //   2: out   pins, 1
    //   3: jmp   x--, 2        [6]
    unimplemented();
}

static void check_encoders(void) {
    static const uint16_t addition_expected[9] = {
        0x80a0, 0xa02f, 0x80a0, 0xa047, 0x0006, 0x0046, 0x0085, 0xa0c9, 0x8020,
    };
    static const uint16_t uart_tx_expected[4] = {
        0x9fa0, 0xf727, 0x6001, 0x0642,
    };

    for (unsigned int idx = 0; idx < 9; idx++) {
        if (addition_program[idx] != addition_expected[idx])
            panic("addition[%d]: got 0x%x, expected 0x%x",
                  idx, addition_program[idx], addition_expected[idx]);
    }
    for (unsigned int idx = 0; idx < 4; idx++) {
        if (uart_tx_program[idx] != uart_tx_expected[idx])
            panic("uart_tx[%d]: got 0x%x, expected 0x%x",
                  idx, uart_tx_program[idx], uart_tx_expected[idx]);
    }

    printk("check_encoders: addition (9) + uart_tx (4) matched!\n");
}

static void addition_jit_init(pio_hw_t *pio, unsigned int sm) {
    // TODO: load addition_program onto pio sm, set wrap 0..8, and enable sm
    unimplemented();
}

static void uart_tx_jit_init(pio_hw_t *pio, unsigned int sm, unsigned int pin, unsigned int baud) {
    // TODO: load uart_tx_program onto pio0 sm0 and configure pin (use pio_set / pio_jmp instead of raw hex)
    unimplemented();
}

static void uart_tx_puts(pio_hw_t *pio, unsigned int sm, const char *str) {
    while (*str)
        pio_sm_put(pio, sm, (uint32_t)(unsigned char)*str++);
}

static void uart_tx_flush(pio_hw_t *pio, unsigned int sm) {
    while (!(pio->fstat & (1u << (24 + sm))))
        ;
    for (volatile unsigned int delay = 0; delay < 50'000; delay++)
        ;
}

void notmain(void) {
    while (!(resets->reset_done & RESET_UART0))
        ;
    uart_init(uart0, 115200, 150'000'000);

    resets->reset &= ~RESET_PIO0;
    while (!(resets->reset_done & RESET_PIO0))
        ;

    emit_programs();
    check_encoders();

    // Run JIT-assembled addition on pio0 sm0.
    addition_jit_init(pio0, 0);
    for (uint32_t i = 0; i < 100; i++) {
        uint32_t a = i;
        uint32_t b = i * 3;
        pio_sm_put(pio0, 0, a);
        pio_sm_put(pio0, 0, b);
        uint32_t got = pio_sm_get(pio0, 0);
        if (got != a + b)
            panic("addition mismatch: %d + %d = %d", a, b, got);
    }
    printk("JIT addition passed (100 trials)!\n");
    uart_flush(uart0);

    // Take over GP0 with JIT-assembled UART TX on pio0 sm0.
    uart_tx_jit_init(pio0, 0, PIO_TX_PIN, PIO_BAUD);
    for (unsigned int line = 0; line < 3; line++)
        uart_tx_puts(pio0, 0, "Hello from PIO JIT UART TX!\r\n");
    uart_tx_puts(pio0, 0, "\r\nDone. Rebooting.\r\nDONE!!!\r\n");
    uart_tx_flush(pio0, 0);

    pico2_reboot_immediate();
}
