#ifndef EXECUTION_H
#define EXECUTION_H

#include <stdint.h>

#include "cpu.h"

void clear_screen();
void print_cursor();
void print_cpu_state(CPU *cpu);
void print_stack(CPU *cpu);
void print_stack_and_cpu(CPU *cpu);
void print_mem_page(CPU *cpu, uint8_t page);

uint32_t execute_to_brk(CPU *cpu);
uint32_t execute_to_brk_stepped(CPU *cpu);

#endif