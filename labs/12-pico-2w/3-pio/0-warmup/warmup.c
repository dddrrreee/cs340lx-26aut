#include "rp2350.h"
#include "pio.h"

// TODO: fill in the 3 instructions (rp2350 ch 11.4):
//   0: pull block
//   1: mov  isr, ~osr
//   2: push block
static const uint16_t warmup_program_instructions[3] = {
    0,
    0,
    0,
};

static void warmup_program_init(pio_hw_t *pio, unsigned int sm) {
    pio_sm_init(pio, sm);

    // TODO: set SMx_EXECCTRL wrap bounds 0..2 (WRAP_BOTTOM [11:7], WRAP_TOP [16:12])
    // and enable the state machine
    unimplemented();
}

void notmain(void) {
    while (!(resets->reset_done & RESET_UART0))
        ;
    uart_init(uart0, 115200, 150'000'000);

    resets->reset &= ~RESET_PIO0;
    while (!(resets->reset_done & RESET_PIO0))
        ;

    pio_hw_t *pio = pio0;
    unsigned int sm = 0;

    pio_load_program(pio, warmup_program_instructions, 3);
    warmup_program_init(pio, sm);

    for (uint32_t value = 0; value < 16; value++) {
        pio_sm_put(pio, sm, value);
        uint32_t got = pio_sm_get(pio, sm);
        uint32_t expected = ~value;
        if (got != expected)
            panic("warmup mismatch: sent 0x%x, got 0x%x, expected 0x%x", value, got, expected);
    }

    printk("SUCCESS: PIO warmup passed!\n");
    pico2_reboot();
}
