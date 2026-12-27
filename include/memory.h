#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stddef.h>

#define MAX_ADDR (UINT16_MAX + 1)
#define MAX_BYTES MAX_ADDR
#define PROGRAM_LOAD_ADDR 0x8000

#define STACK_OFFSET 0x0100
#define STACK_RESET 0xFD

#define NMI_VEC_0 0xFFFA
#define NMI_VEC_1 0xFFFB

#define RESET_VEC_0 0xFFFC
#define RESET_VEC_1 0xFFFD

#define IRQ_VEC_0 0xFFFE
#define IRQ_VEC_1 0xFFFF

uint8_t readmemory(uint16_t addr);
void writememory(uint16_t addr, uint8_t val);
int loadmemory(const char *file_name);

// For sst tests
uint8_t* cpy_mem(void);
void zero_mem(void);
void fill_mem(uint8_t *buf, size_t size);

#endif