#include "sc_print.h"
#include <stdint.h>
#include "npu.h"

static inline uint64_t read_cycle_32(void) {
    uint32_t hi1, lo, hi2;
    do {
        asm volatile ("csrr %0, cycleh" : "=r"(hi1));
        asm volatile ("csrr %0, cycle"  : "=r"(lo));
        asm volatile ("csrr %0, cycleh" : "=r"(hi2));
    } while (hi1 != hi2);
    return ((uint64_t)hi1 << 32) | lo;
}

extern const uint32_t layer0[];
extern const uint32_t layer0_size;
extern const uint32_t layer1[];
extern const uint32_t layer1_size;
extern const uint32_t layer2[];
extern const uint32_t layer2_size;
extern const uint32_t layer3[];
extern const uint32_t layer3_size;
extern const uint32_t layer4[];
extern const uint32_t layer4_size;
extern const uint32_t inst0[];
extern const uint32_t inst0_size;
extern const uint32_t inst1[];
extern const uint32_t inst1_size;
extern int out_addr, out_len;
extern const uint32_t test0[];
extern const uint32_t test1[];
extern const uint32_t test2[];
extern const uint32_t test3[];
extern const uint32_t test4[];
extern const uint32_t test5[];
extern const uint32_t test6[];
extern const uint8_t test_labels[];

#define copy_layer(gind, layer_ind) \
    for(uint32_t i = 0;i<layer##layer_ind##_size;i++){ \
        NPU_MEM[gind] = layer##layer_ind[i]; \
        gind++; \
    }
#define copy_inst(pe) \
    NPU->instr_fifo[pe] = 0; NPU->instr_fifo[pe] = 0; \
    for(uint32_t i = 0;i<inst##pe##_size;i++){ \
        NPU->instr_fifo[pe] = inst##pe[i]; \
    }

void test_mnist(int ind, const uint32_t* p) {
    for(int i = 0;i<13;i++) {
        NPU_MEM[i+1] = p[i];
    }
    NPU->control = 0x1;
    for(uint32_t i = 0;i<10000;i++){
        asm volatile ("nop");
    }
    NPU->control = 0x0;
    sc_printf("labels:  0 1 2 3  4 5 6 7  8 9 ###\n");
    sc_printf("test %d: ", test_labels[ind]);
    for(uint32_t j = 0;j<out_len;j++)
        sc_printf("%08x ", NPU_MEM[out_addr+j]);
    sc_printf("\n");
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
    NPU->control = 0x0;
    uint32_t gind = 1;
    copy_layer(gind, 0);
    copy_layer(gind, 1);
    copy_layer(gind, 2);
    copy_layer(gind, 3);
    copy_layer(gind, 4);
    sc_printf("%d %x\n",gind, NPU_MEM[gind-1]);
    copy_inst(0);
    copy_inst(1);

    test_mnist(0,test0);
    test_mnist(1,test1);
    test_mnist(2,test2);
    test_mnist(3,test3);
    test_mnist(4,test4);
    test_mnist(5,test5);
    test_mnist(6,test6);
    return 0;
}