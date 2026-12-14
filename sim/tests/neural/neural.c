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
    int start = read_cycle_32();
    for(int i = 0;i<13;i++) {
        NPU_MEM[i+1] = p[i];
    }
    int start1 = read_cycle_32();
    NPU->control = 0x1;
    while(!(NPU->control & 0x2))
        asm volatile ("nop");
    NPU->control = 0x0;
    int end = read_cycle_32();
    sc_printf("test npu  : ");
    for(uint32_t j = 0;j<out_len;j++)
        sc_printf("%08x ", NPU_MEM[out_addr+j]);
    sc_printf("\n");
    sc_printf("cycles npu: %d %d\n", (end-start), (end-start1));
}
int8_t sigmoid_table[256] = { // q.4
    8, 8, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11,
    11, 11, 12, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13, 13, 13, 13,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4,
    4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7
};
int16_t check_boundaries(int16_t v) {
    if(v > INT8_MAX) {
        v = INT8_MAX;
    } else if (v <= INT8_MIN) {
        v = INT8_MIN+1;
    }
    return v;
}
void make_dotprod(const uint32_t* weights, const int8_t* input, int in_size, int out_size, int16_t* out) {
    int step = in_size / 4 + (in_size % 4 != 0);
    for(int neuron = 0;neuron < out_size; neuron++) {
        union {
            uint32_t i;
            int8_t b[4];
        } layer_d;
        int16_t sum = 0;
        for(int i = 0;i < in_size; i++) {
            if(i%4 == 0) {
                layer_d.i = weights[i/4+step*neuron];
            }
            int16_t prod = (int16_t)layer_d.b[i%4] * (int16_t)input[i];
            if (prod >= 1<<11) {
                sum += 0x7f;
            } else if (prod <= -(1<<11)) {
                sum -= 0x7f;
            } else {
                uint16_t prod_ = (uint16_t)prod;
                prod_ >>= 4;
                prod_ &= 0xff;
                sum += (int8_t)prod_;
            }
            if(i%4 == 3 || i == in_size-1) {
                out[neuron] = check_boundaries(out[neuron]+check_boundaries(sum));
                sum = 0;
            }
        }
    }
}
void test_mnist_cpu(int ind, const uint32_t* p) {
    int start = read_cycle_32();

    // layer 1: 1x49 @ 49@10 -> 1x10
    int16_t layer1_out[10];
    for(int i = 0;i<10;i++) layer1_out[i] = 0;
    const int8_t* in = (const int8_t*)p;
    make_dotprod(layer1, in, 52, 10, layer1_out);

    // layer 2: sigmoid
    int8_t layer2_out[12];
    for(int i = 0;i<12;i++) layer2_out[i] = 0;
    for(int neuron = 0;neuron < 10;neuron ++) {
        // Странная индексация из-за перевода little-endian в big-endian
        layer2_out[(neuron/4)*4 + 3-neuron%4] = sigmoid_table[((unsigned)layer1_out[neuron])&0xff];
    }

    // layer 3: 1x10 @ 10@10 -> 1x10
    int16_t layer3_out[10];
    for(int i = 0;i<10;i++) layer3_out[i] = 0;
    make_dotprod(layer3, layer2_out, 12, 10, layer3_out);

    // layer 4: sigmoid
    int8_t layer4_out[12];
    for(int neuron = 0;neuron < 10;neuron ++) {
        layer4_out[neuron] = sigmoid_table[((unsigned)layer3_out[neuron])&0xff];
    }

    // end
    int end = read_cycle_32();
    sc_printf("test cpu  : ");
    for(int i = 0;i<10;i++) {
        sc_printf("%02x", (uint8_t)layer4_out[i]);
        if(i % 4 == 3) sc_printf(" ");
    }
    sc_printf("\n");
    sc_printf("cycles cpu: %d\n", (end-start));
}
void comp(int ind, const uint32_t* p) {
    sc_printf("true label: %d\n", test_labels[ind]);
    sc_printf("labels    :  0 1 2 3  4 5 6 7  8 9\n");
    test_mnist(ind, p);
    test_mnist_cpu(ind, p);
    sc_printf("\n");
}

int main()
{
    sc_printf("Hello from SCR1 and npu!\n");
    NPU->control = 0x0;
    uint32_t gind = 1;
    copy_layer(gind, 0);
    copy_layer(gind, 1);
    copy_layer(gind, 2);
    copy_layer(gind, 3);
    copy_layer(gind, 4);
    copy_inst(0);
    copy_inst(1);

    comp(0,test0);
    comp(1,test1);
    comp(2,test2);
    comp(3,test3);
    comp(4,test4);
    comp(5,test5);
    comp(6,test6);
    return 0;
}