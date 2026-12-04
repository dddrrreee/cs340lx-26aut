#include "rp2350.h"

void notmain() {
    while (!(resets->reset_done & RESET_UART0));

    uart_init(uart0, 115200, 150'000'000);

    printk("hello!\n");

    pico2_reboot();
}
