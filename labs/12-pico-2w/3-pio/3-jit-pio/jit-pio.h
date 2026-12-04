#pragma once

#include "rp2350.h"

// 16-bit PIO instruction layout (rp2350 ch 11.4):
//   [15:13] op | [12:8] delay/side-set | [7:5] arg1 | [4:0] arg2
static inline uint16_t pio_encode(uint16_t op, uint16_t arg1, uint16_t arg2) {
    if (op >= 8 || arg1 >= 8 || arg2 >= 32)
        panic("pio_encode: field out of range (op=%d arg1=%d arg2=%d)", op, arg1, arg2);

    return (uint16_t)((op << 13) | (arg1 << 5) | arg2);
}

// delay / side-set modifiers (bits [12:8], ch 11.5.1)

static inline uint16_t pio_delay(uint16_t instr, uint16_t cycles) {
    // TODO: range-check cycles < 32 and OR into bits [12:8]
    unimplemented();
}

// mandatory side-set (SIDE_EN = 0): side_val in top side_pins bits, delay below
static inline uint16_t pio_side(uint16_t instr, uint16_t side_pins,
                                uint16_t side_val, uint16_t delay) {
    // TODO
    unimplemented();
}

// optional side-set (SIDE_EN = 1): bit 12 = enable, then side_val, then delay
static inline uint16_t pio_opt_side(uint16_t instr, uint16_t side_pins,
                                    uint16_t side_val, uint16_t delay) {
    // TODO
    unimplemented();
}

enum {
    PIO_JMP_ALWAYS   = 0b000,
    PIO_JMP_NOT_X    = 0b001,
    PIO_JMP_X_DEC    = 0b010,
    PIO_JMP_NOT_Y    = 0b011,
    PIO_JMP_Y_DEC    = 0b100,
    PIO_JMP_X_NE_Y   = 0b101,
    PIO_JMP_PIN      = 0b110,
    PIO_JMP_NOT_OSRE = 0b111,
};

enum {
    PIO_WAIT_GPIO   = 0b00,
    PIO_WAIT_PIN    = 0b01,
    PIO_WAIT_IRQ    = 0b10,
    PIO_WAIT_JMPPIN = 0b11,
};

enum {
    PIO_IN_PINS = 0b000,
    PIO_IN_X    = 0b001,
    PIO_IN_Y    = 0b010,
    PIO_IN_NULL = 0b011,
    PIO_IN_ISR  = 0b110,
    PIO_IN_OSR  = 0b111,
};

enum {
    PIO_OUT_PINS    = 0b000,
    PIO_OUT_X       = 0b001,
    PIO_OUT_Y       = 0b010,
    PIO_OUT_NULL    = 0b011,
    PIO_OUT_PINDIRS = 0b100,
    PIO_OUT_PC      = 0b101,
    PIO_OUT_ISR     = 0b110,
    PIO_OUT_EXEC    = 0b111,
};

enum {
    PIO_MOV_DST_PINS    = 0b000,
    PIO_MOV_DST_X       = 0b001,
    PIO_MOV_DST_Y       = 0b010,
    PIO_MOV_DST_PINDIRS = 0b011,
    PIO_MOV_DST_EXEC    = 0b100,
    PIO_MOV_DST_PC      = 0b101,
    PIO_MOV_DST_ISR     = 0b110,
    PIO_MOV_DST_OSR     = 0b111,
};

enum {
    PIO_MOV_OP_NONE   = 0b00,
    PIO_MOV_OP_INVERT = 0b01,
    PIO_MOV_OP_BITREV = 0b10,
};

enum {
    PIO_MOV_SRC_PINS   = 0b000,
    PIO_MOV_SRC_X      = 0b001,
    PIO_MOV_SRC_Y      = 0b010,
    PIO_MOV_SRC_NULL   = 0b011,
    PIO_MOV_SRC_STATUS = 0b101,
    PIO_MOV_SRC_ISR    = 0b110,
    PIO_MOV_SRC_OSR    = 0b111,
};

enum {
    PIO_SET_PINS    = 0b000,
    PIO_SET_X       = 0b001,
    PIO_SET_Y       = 0b010,
    PIO_SET_PINDIRS = 0b100,
};

static inline uint16_t pio_jmp(uint16_t cond, uint16_t addr) {
    return pio_encode(0b000, cond, addr);
}

static inline uint16_t pio_wait(uint16_t polarity, uint16_t src, uint16_t index) {
    // TODO
    unimplemented();
}

// bit_count 1..32 (32 encodes as 0)
static inline uint16_t pio_in(uint16_t src, uint16_t bit_count) {
    // TODO
    unimplemented();
}

// bit_count 1..32 (32 encodes as 0)
static inline uint16_t pio_out(uint16_t dst, uint16_t bit_count) {
    // TODO
    unimplemented();
}

static inline uint16_t pio_push(uint16_t if_full, uint16_t block) {
    // TODO
    unimplemented();
}

static inline uint16_t pio_pull(uint16_t if_empty, uint16_t block) {
    // TODO
    unimplemented();
}

static inline uint16_t pio_mov(uint16_t dst, uint16_t op, uint16_t src) {
    // TODO
    unimplemented();
}

static inline uint16_t pio_irq(uint16_t clear, uint16_t wait, uint16_t index) {
    // TODO
    unimplemented();
}

static inline uint16_t pio_set(uint16_t dst, uint16_t data) {
    // TODO
    unimplemented();
}

// nop is mov y, y (0xa042)
static inline uint16_t pio_nop(void) {
    // TODO
    unimplemented();
}
