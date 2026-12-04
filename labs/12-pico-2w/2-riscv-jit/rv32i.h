#pragma once

#include "rp2350.h"
#include "bit-support.h"

// RV32I base formats (riscv-spec vol I ch 2.1.2, p28)

// I-type: [31:20] imm[11:0] | [19:15] rs1 | [14:12] funct3 | [11:7] rd | [6:0] opcode
static inline uint32_t riscv_itype(int32_t imm12, uint32_t rs1, uint32_t funct3,
                                   uint32_t rd, uint32_t opcode) {
    if (imm12 < -2048 || imm12 > 2047)
        panic("riscv_itype: signed 12-bit immediate %d out of range", imm12);
    if (rs1 >= 32 || funct3 >= 8 || rd >= 32 || opcode >= 128)
        panic("riscv_itype: field out of range");

    return (bits_get(imm12, 0, 11) << 20)
         | (rs1    << 15)
         | (funct3 << 12)
         | (rd     << 7)
         | opcode;
}

// S-type: [31:25] imm[11:5] | [24:20] rs2 | [19:15] rs1 | [14:12] funct3 | [11:7] imm[4:0] | [6:0] opcode
static inline uint32_t riscv_stype(int32_t imm12, uint32_t rs2, uint32_t rs1,
                                   uint32_t funct3, uint32_t opcode) {
    // TODO: range-check and pack S-type fields
    unimplemented();
}

// J-type: [31] imm[20] | [30:21] imm[10:1] | [20] imm[11] | [19:12] imm[19:12] | [11:7] rd | [6:0] opcode
static inline uint32_t riscv_jtype(int32_t offset, uint32_t rd, uint32_t opcode) {
    // TODO: check offset is even and fits in signed 21 bits, then pack J-type fields
    unimplemented();
}

static inline uint32_t riscv_addi(uint32_t rd, uint32_t rs1, int32_t imm12) {
    // TODO
    unimplemented();
}

static inline uint32_t riscv_lw(uint32_t rd, uint32_t rs1, int32_t imm12) {
    // TODO
    unimplemented();
}

static inline uint32_t riscv_jalr(uint32_t rd, uint32_t rs1, int32_t imm12) {
    // TODO
    unimplemented();
}

static inline uint32_t riscv_sw(uint32_t rs2, uint32_t rs1, int32_t imm12) {
    // TODO
    unimplemented();
}

// src = address of this jal instruction (where you're jumping from)
// dst = target address (where you're jumping to)
static inline uint32_t riscv_jal(uint32_t rd, uint32_t src, uint32_t dst) {
    // TODO: compute pc-relative offset (dst - src) and encode with riscv_jtype
    unimplemented();
}
