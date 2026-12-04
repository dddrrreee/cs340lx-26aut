#pragma once
#include <stdint.h>

#define PIO0_BASE 0x50200000
#define PIO1_BASE 0x50300000
#define PIO2_BASE 0x50400000
#define PIO_INSTRUCTION_COUNT 32

// okboot leaves clk_sys at 12 MHz (clk_peri is 150 MHz)
#define PIO_CLK_HZ 12'000'000

typedef volatile uint32_t io_rw_32;
typedef const volatile uint32_t io_ro_32;
typedef volatile uint32_t io_wo_32;

typedef struct {
    io_rw_32 clkdiv;    // +0x00: SMx_CLKDIV
    io_rw_32 execctrl;  // +0x04: SMx_EXECCTRL
    io_rw_32 shiftctrl; // +0x08: SMx_SHIFTCTRL
    io_ro_32 addr;      // +0x0c: SMx_ADDR
    io_rw_32 instr;     // +0x10: SMx_INSTR
    io_rw_32 pinctrl;   // +0x14: SMx_PINCTRL
} pio_sm_hw_t;

typedef struct {
    io_rw_32 inte;
    io_rw_32 intf;
    io_ro_32 ints;
} pio_irq_ctrl_hw_t;

// rp2350 ch 11.7
typedef struct {
    io_rw_32 ctrl;                  // 0x000: CTRL
    io_ro_32 fstat;                 // 0x004: FSTAT
    io_rw_32 fdebug;                // 0x008: FDEBUG
    io_ro_32 flevel;                // 0x00c: FLEVEL
    io_wo_32 txf[4];                // 0x010-0x01c: TXF0..3
    io_ro_32 rxf[4];                // 0x020-0x02c: RXF0..3
    io_rw_32 irq;                   // 0x030: IRQ
    io_wo_32 irq_force;             // 0x034: IRQ_FORCE
    io_rw_32 input_sync_bypass;     // 0x038: INPUT_SYNC_BYPASS
    io_ro_32 dbg_padout;            // 0x03c: DBG_PADOUT
    io_ro_32 dbg_padoe;             // 0x040: DBG_PADOE
    io_ro_32 dbg_cfginfo;           // 0x044: DBG_CFGINFO
    io_wo_32 instr_mem[32];         // 0x048-0x0c4: INSTR_MEM0..31
    pio_sm_hw_t sm[4];              // 0x0c8-0x124: SM0..3
    io_rw_32 rxf_putget[4][4];      // 0x128-0x164: RXF0..3_PUTGET0..3
    io_rw_32 gpiobase;              // 0x168: GPIOBASE
    io_ro_32 intr;                  // 0x16c: INTR
    union {
        struct {
            io_rw_32 inte0;         // 0x170
            io_rw_32 intf0;         // 0x174
            io_ro_32 ints0;         // 0x178
            io_rw_32 inte1;         // 0x17c
            io_rw_32 intf1;         // 0x180
            io_ro_32 ints1;         // 0x184
        };
        pio_irq_ctrl_hw_t irq_ctrl[2];
    };
} pio_hw_t;

static_assert(sizeof(pio_hw_t) == 0x0188, "");

#define pio0 ((pio_hw_t *)PIO0_BASE)
#define pio1 ((pio_hw_t *)PIO1_BASE)
#define pio2 ((pio_hw_t *)PIO2_BASE)

void pio_load_program(pio_hw_t *pio, const uint16_t *instrs, unsigned int length);
void pio_sm_init(pio_hw_t *pio, unsigned int sm);
void pio_sm_enable(pio_hw_t *pio, unsigned int sm);
void pio_sm_disable(pio_hw_t *pio, unsigned int sm);
void pio_sm_put(pio_hw_t *pio, unsigned int sm, uint32_t data);
uint32_t pio_sm_get(pio_hw_t *pio, unsigned int sm);
