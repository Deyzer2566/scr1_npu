#include "sc_print.h"
#include <stdint.h>

typedef volatile uint32_t __IO;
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
    sc_printf("%x %x\n", *(__IO*)0x30000000, *(__IO*)0x30080000); // 0 67676900
    *(__IO*)0x30000000 = 0x7b;
    *(__IO*)0x30080004 = 0x69420;
    *(__IO*)0x30080004 = 0x123;
    sc_printf("%x %x\n", *(__IO*)0x30000000, *(__IO*)0x30080000); // 7b 67676900
    // СМ вывод verilator, что instruction_mem[0]==0x2300069420 (4 столбец)
    return 0;
}