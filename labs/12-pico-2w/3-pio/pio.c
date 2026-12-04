#include "rp2350.h"
#include "pio.h"

void pio_load_program(pio_hw_t *pio, const uint16_t *instrs, unsigned int length) {
    // TODO
    unimplemented();
}

void pio_sm_enable(pio_hw_t *pio, unsigned int sm) {
    // TODO
    unimplemented();
}

void pio_sm_disable(pio_hw_t *pio, unsigned int sm) {
    // TODO
    unimplemented();
}

void pio_sm_init(pio_hw_t *pio, unsigned int sm) {
    // TODO: disable sm, reset sm regs to clean defaults, flush fifos
    // (toggle FJOIN_RX twice), clear FDEBUG, restart sm + clkdiv, force PC to 0
    unimplemented();
}

void pio_sm_put(pio_hw_t *pio, unsigned int sm, uint32_t data) {
    // TODO
    unimplemented();
}

uint32_t pio_sm_get(pio_hw_t *pio, unsigned int sm) {
    // TODO
    unimplemented();
}
