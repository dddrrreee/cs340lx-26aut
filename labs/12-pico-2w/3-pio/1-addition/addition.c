#include "rp2350.h"
#include "bit-support.h"
#include "pio.h"

static const uint16_t addition_program_instructions[] = {
            //    .wrap_target
    0x80a0, // 0: pull  block
    0xa02f, // 1: mov   x, ~osr
    0x80a0, // 2: pull  block
    0xa047, // 3: mov   y, osr
    0x0006, // 4: jmp   6
    0x0046, // 5: jmp   x--, 6
    0x0085, // 6: jmp   y--, 5
    0xa0c9, // 7: mov   isr, ~x
    0x8020, // 8: push  block
            //    .wrap
};

static inline void addition_program_init(pio_hw_t *pio, unsigned int sm) {
    pio_sm_init(pio, sm);

    // TODO: set SMx_EXECCTRL wrap bounds 0..8 and enable sm
    unimplemented();
}

uint32_t do_addition(pio_hw_t *pio, unsigned int sm, uint32_t a, uint32_t b) {
    pio_sm_put(pio, sm, a);
    pio_sm_put(pio, sm, b);
    return pio_sm_get(pio, sm);
}

void notmain() {
    while (!(resets->reset_done & RESET_UART0));

    // de-asserting the reset values
    resets->reset &= ~RESET_PIO0;
    resets->reset &= ~RESET_PIO1;
    resets->reset &= ~RESET_PIO2;

    while (!(resets->reset_done & RESET_PIO0));
    while (!(resets->reset_done & RESET_PIO1));
    while (!(resets->reset_done & RESET_PIO2));

    uart_init(uart0, 115200, 150'000'000);

    pio_hw_t *pio = pio0;
    uint32_t sm = 0;
    pio_load_program(pio, addition_program_instructions, 9);
    addition_program_init(pio, sm);

    printk("hello!\n");
    printk("Doing some random additions\n");

    for (int i = 0; i < 100; i++) {
        uint32_t a = i;
        uint32_t b = i * 3;
        printk("%d + %d = %d\n", a, b, do_addition(pio, sm, a, b));
    }

    pico2_reboot();
}
