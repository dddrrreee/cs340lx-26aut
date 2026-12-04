#include "rp2350.h"

void notmain(void) {
    while (!(resets->reset_done & RESET_UART0));
    uart_init(uart0, 115200, 150'000'000);

    enum { out_pin = 4, in_pin = 5, num_trials = 10 };
    gpio_set_output(out_pin);
    gpio_set_input(in_pin);

    for (unsigned trial = 0; trial < num_trials; trial++) {
        unsigned expected = trial & 1u;
        gpio_write(out_pin, expected);

        // wait for 2-cycle input sync
        for (volatile unsigned delay = 0; delay < 16; delay++)
            ;

        unsigned actual = gpio_read(in_pin);
        if (actual != expected)
            panic("trial %d: wrote %d to GP%d, read %d on GP%d",
                  trial, expected, out_pin, actual, in_pin);
    }

    printk("SUCCESS: GP%d -> GP%d loopback passed (%d trials)\n",
           out_pin, in_pin, num_trials);
    pico2_reboot();
}
