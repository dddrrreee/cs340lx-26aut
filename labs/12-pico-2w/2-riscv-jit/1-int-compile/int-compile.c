#include "rp2350.h"
#include "bit-support.h"
#include "rv32i.h"
#include "demand.h"

#define NELEM(x) (sizeof(x) / sizeof(x)[0])

typedef void (*int_fp)(void);

static volatile unsigned cnt = 0;

// p302 rp2350 -> mcycle off by default, needs to be turned on (see p290)
static inline void cycle_cnt_init(void) {
    // TODO: enable mcycle via mcountinhibit
    unimplemented();
}

unsigned long get_cycles(void) {
    // TODO: read cycle CSR
    unimplemented();
}

// fake little "interrupt" handlers: useful just for measurement
void int_0() { cnt++; }
void int_1() { cnt++; }
void int_2() { cnt++; }
void int_3() { cnt++; }
void int_4() { cnt++; }
void int_5() { cnt++; }
void int_6() { cnt++; }
void int_7() { cnt++; }

void generic_call_int(int_fp *intv, unsigned n) {
    for (unsigned i = 0; i < n; i++)
        intv[i]();
}

// you will generate this dynamically
void specialized_call_int(void) {
    int_0();
    int_1();
    int_2();
    int_3();
    int_4();
    int_5();
    int_6();
    int_7();
}

void int_compile(int_fp *intv) {
    static uint32_t code[48];

    // TODO: emit direct calls to intv[0..7], then time 10 calls with get_cycles()
    unimplemented();
}

void notmain(void) {
    while (!(resets->reset_done & RESET_UART0));
    uart_init(uart0, 115200, 150'000'000);

    printk("interrupt handling!\n");

    int_fp intv[] = {
        int_0,
        int_1,
        int_2,
        int_3,
        int_4,
        int_5,
        int_6,
        int_7
    };

    cycle_cnt_init();
    unsigned n = NELEM(intv);
    printk("n = %d\n", n);
    unsigned long cycles = get_cycles();
    printk("cycles = %x\n", cycles);

    cnt = 0;
    unsigned long start = get_cycles();
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    generic_call_int(intv, n);
    unsigned long end = get_cycles();
    demand(cnt == n*10, "cnt=%d, expected=%d\n", cnt, n*10);
    unsigned long dif = end - start;
    printk("generic (x10) = %d\n", dif);

    cnt = 0;
    start = get_cycles();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    specialized_call_int();
    end = get_cycles();
    demand(cnt == n*10, "cnt=%d, expected=%d\n", cnt, n*10);
    dif = end - start;
    printk("specialized (x10) = %d\n", dif);

    cnt = 0;
    int_compile(intv);
    demand(cnt == n*10, "cnt=%d, expected=%d\n", cnt, n*10);

    pico2_reboot();
}
