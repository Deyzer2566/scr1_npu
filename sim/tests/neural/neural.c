#include "sc_print.h"
#include <stdint.h>

static inline uint64_t read_cycle_32(void) {
    uint32_t hi1, lo, hi2;
    do {
        asm volatile ("csrr %0, cycleh" : "=r"(hi1));
        asm volatile ("csrr %0, cycle"  : "=r"(lo));
        asm volatile ("csrr %0, cycleh" : "=r"(hi2));
    } while (hi1 != hi2);
    return ((uint64_t)hi1 << 32) | lo;
}

int main()
{
    int a = read_cycle_32();
    int a1 = read_cycle_32();
    volatile int b = 0;
    for(int i = 0;i<123;i++)
        b += i;
    int c = read_cycle_32();
    sc_printf("Hello from SCR1 and npu! %d %d %d %d\n", a, a1, c, (int)read_cycle_32());
    for(int i = 0; i < 10;i++)
        sc_printf("%x %d\n", *(int*)0x30000, *(int*)0x30004);
    return 0;
}