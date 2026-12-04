#include "rp2350.h"
#include "pio.h"

#define PIO_TX_PIN 0

// 8N1 uart tx at 8 cycles/bit (1 optional side-set pin)
//   0: pull block  side 1 [7]  ; idle / stop bit
//   1: set x, 7    side 0 [7]  ; start bit
//   2: out pins, 1             ; 1 data bit (LSB first)
//   3: jmp x--, 2         [6]  ; 8 bits total
static const uint16_t uart_tx_program_instructions[] = {
    0x9fa0,
    0xf727,
    0x6001,
    0x0642,
};

static void uart_tx_program_init(pio_hw_t *pio, unsigned int sm, unsigned int pin, unsigned int baud) {
    pio_sm_init(pio, sm);

    // TODO: pre-drive pin high as output before muxing to PIO0, then configure
    // execctrl (optional side-set + wrap), shiftctrl, pinctrl, and clkdiv (PIO_CLK_HZ),
    // restart sm + clkdiv, jump to 0, and enable sm
    unimplemented();
}

static void uart_tx_putc(pio_hw_t *pio, unsigned int sm, char ch) {
    pio_sm_put(pio, sm, (uint32_t)ch);
}

static void uart_tx_puts(pio_hw_t *pio, unsigned int sm, const char *str) {
    while (*str)
        uart_tx_putc(pio, sm, *str++);
}

static void uart_tx_flush(pio_hw_t *pio, unsigned int sm) {
    // wait for FSTAT.TXEMPTY [27:24]
    while (!(pio->fstat & (1u << (24 + sm))))
        ;
    // wait for last frame to shift out
    for (volatile unsigned int delay = 0; delay < 50'000; delay++)
        ;
}

void notmain(void) {
    resets->reset &= ~RESET_PIO0;
    while (!(resets->reset_done & RESET_PIO0))
        ;

    pio_hw_t *pio = pio0;
    unsigned int sm = 0;

    pio_load_program(pio, uart_tx_program_instructions, 4);
    uart_tx_program_init(pio, sm, PIO_TX_PIN, 115200);

    for (unsigned int line = 0; line < 5; line++) {
        uart_tx_puts(pio, sm, "Hello, world! (from PIO!)\r\n");
    }
    uart_tx_puts(pio, sm, "\r\nDone. Rebooting.\r\nDONE!!!\r\n");
    uart_tx_flush(pio, sm);

    pico2_reboot_immediate();
}
