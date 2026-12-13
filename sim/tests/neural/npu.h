#pragma once
typedef volatile uint32_t __IO;
struct NPU_control {
    __IO control;
    __IO instr_fifo[2];
};
static struct NPU_control *NPU = (struct NPU_control*)0x30080000;

static __IO *NPU_MEM = (__IO*)0x30000000;