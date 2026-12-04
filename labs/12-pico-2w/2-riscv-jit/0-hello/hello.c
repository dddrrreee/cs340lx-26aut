#include "rp2350.h"
#include "bit-support.h"
#include "rv32i.h"

void derive_sw(void) {
    asm volatile("sw ra, 12(sp)");
    asm volatile("sw s2, 12(sp)");
    asm volatile("sw s3, 12(sp)");
    asm volatile("sw s4, 12(sp)");
    asm volatile("sw s5, 12(sp)");
    asm volatile("sw s6, 12(sp)");
    asm volatile("sw s7, 12(sp)");
    asm volatile("sw s8, 12(sp)");
    asm volatile("sw s9, 12(sp)");
    asm volatile("sw s10, 12(sp)");
}

void derive_addi(void) {
    asm volatile("addi ra, ra, 0");
    asm volatile("addi ra, s1, 0");
    asm volatile("addi ra, s2, 0");
    asm volatile("addi s1, ra, 0");
    asm volatile("addi ra, ra, 2");
    asm volatile("addi ra, ra, 16");
    asm volatile("addi ra, ra, 12");
    asm volatile("addi ra, s1, 10");
}

void derive_jalr(void) {
    asm volatile("jalr zero, 0(ra)");
}

void hello1(void) {
    printk("hello world 1\n");
}

// Emit a trampoline in code[] that saves ra (keep sp 16-byte aligned),
// calls fn, restores ra, and returns.
void jit_hello(void *fn, void *arg) {
    static uint32_t code[8];
    uint32_t addr = (uint32_t)fn;

    // TODO: emit trampoline into code[] using rv32i.h
    unimplemented();

    printk("emitted code at %x to call routine (%x):\n", code, addr);

    void (*fp)(void *) = (typeof(fp))(code);
    printk("about to call: %x\n", fp);
    printk("--------------------------------------\n");
    fp(arg);
    printk("--------------------------------------\n");
}

void notmain() {
    while (!(resets->reset_done & RESET_UART0));
    uart_init(uart0, 115200, 150'000'000);

#if 0
    // Live instruction derivation from SRAM.
    printk("Deriving RISC-V Instructions\n");

    // --- SW ---
    printk("Deriving sw\n");
    uint32_t *inst = (void*) derive_sw;
    uint32_t NUM_SW = 10;
    printk("inst\thex encoding\tbinary encoding\n");
    for (int i = 0; i < NUM_SW; i++)
        printk("%d:\t[%x]\t[%b]\n", i, inst[i], inst[i]);

    uint32_t always_0 = ~0;
    uint32_t always_1 = ~0;
    for (int i = 0; i < NUM_SW; i++) {
        always_0 &= ~inst[i];
        always_1 &= inst[i];
    }
    uint32_t changed = ~(always_0 | always_1);
    for (int i = 0; i < 32; i++)
        if (changed & (1<<i))
            printk("bit=%d changed\n", i);

    // --- ADDI ---
    printk("Deriving addi\n");
    inst = (void*) derive_addi;
    uint32_t NUM_ADDI = 8;
    printk("inst\thex encoding\tbinary encoding\n");
    for (int i = 0; i < NUM_ADDI; i++)
        printk("%d:\t[%x]\t[%b]\n", i, inst[i], inst[i]);

    always_0 = ~0;
    always_1 = ~0;
    for (int i = 0; i < NUM_ADDI; i++) {
        always_0 &= ~inst[i];
        always_1 &= inst[i];
    }
    changed = ~(always_0 | always_1);
    for (int i = 0; i < 32; i++)
        if (changed & (1<<i))
            printk("bit=%d changed\n", i);

    // --- JALR ---
    printk("Deriving jalr\n");
    inst = (void*) derive_jalr;
    uint32_t NUM_JALR = 1;
    printk("inst\thex encoding\tbinary encoding\n");
    for (int i = 0; i < NUM_JALR; i++)
        printk("%d:\t[%x]\t[%b]\n", i, inst[i], inst[i]);
#endif

    jit_hello(hello1, 0);
    jit_hello(printk, "hello world\n");

    pico2_reboot();
}
