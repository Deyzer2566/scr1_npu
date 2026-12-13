#include "sc_print.h"
#include <stdint.h>

typedef volatile uint32_t __IO;
struct NPU_control {
    __IO control;
    __IO instr_fifo[2];
};
struct NPU_control *NPU = (struct NPU_control*)0x30080000;

__IO *NPU_MEM = (__IO*)0x30000000;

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
    sc_printf("%x %x\n", NPU_MEM[0], NPU->control); // 0 67676900
    NPU_MEM[0] = 0x12345678;
    NPU->instr_fifo[0] = 0x69420;
    NPU->instr_fifo[0] = 0x111;
    sc_printf("%x %x\n", NPU_MEM[0], NPU->control); // 7b 67676900
    NPU->control = 0x1;
    sc_printf("%x %x\n", NPU_MEM[0], NPU->control); // 7b 67676900
    NPU->control = 0x0;
    sc_printf("%x %x\n", NPU_MEM[0], NPU->control); // 7b 67676900
    sc_printf("%x %x\n", NPU_MEM[8192/4], NPU->control); // 69676967 67676900
    sc_printf("%x %x\n", NPU_MEM[8192/4-1], NPU->control); // 0 67676900
    return 0;
}