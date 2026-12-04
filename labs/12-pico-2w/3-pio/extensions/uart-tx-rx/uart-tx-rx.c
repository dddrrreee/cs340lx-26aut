#include "rp2350.h"
#include "pio.h"
#include "jit-pio.h"

#define PIO_TX_PIN 4
#define PIO_RX_PIN 5
#define PIO_BAUD   115200

static void uart_tx_program_init(pio_hw_t *pio, unsigned int sm, unsigned int pin, unsigned int baud) {
    // 8N1 uart tx at 8 cycles/bit (1 optional side-set pin)
    //   0: pull block  side 1 [7]  ; idle / stop bit
    //   1: set x, 7    side 0 [7]  ; start bit
    //   2: out pins, 1             ; 1 data bit (LSB first)
    //   3: jmp x--, 2         [6]  ; 8 bits total

    // TODO: assemble uart_tx_program[4] with jit-pio.h and configure pio0 sm0 on pin
    unimplemented();
}

static void uart_rx_program_init(pio_hw_t *pio, unsigned int sm, unsigned int pin, unsigned int baud) {
    // 8N1 uart rx at 8 cycles/bit
    //   0: wait 0 pin 0        ; start bit
    //   1: set x, 7       [10] ; 1.5 bits to center of bit 0
    //   2: in pins, 1          ; sample 1 bit (shifts right into ISR MSB)
    //   3: jmp x--, 2     [6]  ; 8 bits total
    //   4: push block          ; push byte to RX FIFO
    //   5: wait 1 pin 0        ; stop bit

    // TODO: assemble uart_rx_program[6] with jit-pio.h and configure pio1 sm0 on pin
    unimplemented();
}

static char uart_rx_getc(pio_hw_t *pio, unsigned int sm) {
    // TODO: pop from RX FIFO and extract the received byte (see ch 11.4.4)
    unimplemented();
}

void notmain(void) {
    while (!(resets->reset_done & RESET_UART0))
        ;
    uart_init(uart0, 115200, 150'000'000);

    resets->reset &= ~(RESET_PIO0 | RESET_PIO1);
    while ((resets->reset_done & (RESET_PIO0 | RESET_PIO1)) != (RESET_PIO0 | RESET_PIO1))
        ;

    // init tx first so GP4 idles high before rx waits for start bit
    uart_tx_program_init(pio0, 0, PIO_TX_PIN, PIO_BAUD);
    uart_rx_program_init(pio1, 0, PIO_RX_PIN, PIO_BAUD);

    const char *msg = "Hello from PIO JIT UART TX -> RX!";
    printk("sending:  \"%s\"\n", msg);
    printk("received: \"");
    for (unsigned int idx = 0; msg[idx] != '\0'; idx++) {
        pio_sm_put(pio0, 0, (uint32_t)(unsigned char)msg[idx]);
        char got = uart_rx_getc(pio1, 0);
        printk("%c", got);
        if (got != msg[idx])
            panic("\nloopback mismatch at [%d]: sent 0x%x, got 0x%x",
                  idx, (unsigned char)msg[idx], (unsigned char)got);
    }
    printk("\"\n");

    // 8-byte back-to-back burst (fills TX and RX fifos)
    const char *burst = "01234567";
    for (unsigned int idx = 0; idx < 8; idx++)
        pio_sm_put(pio0, 0, (uint32_t)(unsigned char)burst[idx]);
    for (unsigned int idx = 0; idx < 8; idx++) {
        char got = uart_rx_getc(pio1, 0);
        if (got != burst[idx])
            panic("burst mismatch at [%d]: sent 0x%x, got 0x%x",
                  idx, (unsigned char)burst[idx], (unsigned char)got);
    }
    printk("8-byte back-to-back burst matched: \"%s\"\n", burst);

    printk("SUCCESS: PIO JIT UART TX <-> RX loopback passed!\n");
    pico2_reboot();
}
