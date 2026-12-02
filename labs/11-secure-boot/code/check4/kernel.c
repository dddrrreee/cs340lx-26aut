#include "rpi.h"

/*
 * CHECKPOINT 4: distinguish two valid ARM images.
 *
 * The Makefile builds this source twice with different markers. kernel-a.bin
 * is the signed image. Replacing it with the executable kernel-b.bin while
 * retaining A's 3rdsig.bin tests whether the firmware rejects changed bytes.
 */

#ifndef KERNEL_MARKER
#define KERNEL_MARKER "KERNEL A EXECUTED"
#endif

void notmain(void) {
    printk(KERNEL_MARKER "\n");
    uart_flush_tx();
    for (;;)
        asm volatile("nop");
}
