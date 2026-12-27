#ifndef SST_H
#define SST_H

#include <stdint.h>
#include <cjson/cJSON.h>

#include "cpu.h"

typedef struct {
    // Registers
    int PC;     // program counter
    int SP;     // stack pointer
    int AC;     // accumulator
    int IX;     // index X (X)
    int IY;     // index Y (Y)
    int PR;     // status register
} CPU_STATE;

typedef struct {
    char *name;
    CPU_STATE initial_cpu_state;
    CPU_STATE final_cpu_state;
    CPU_STATE targ_state;
    uint8_t *initial_mem;
    uint8_t *final_mem;
    uint8_t *targ_mem;
} TEST;

int load_file(char** str, const char* file_name);
int fill_cpu_state(cJSON *state_json, CPU_STATE *cpu_state);
int fill_test(cJSON *test_json, TEST *test);
int cpy_flags(CPU *cpu, CPU_STATE *cpu_state);
int cpy_cpu_state(CPU *cpu, CPU_STATE *cpu_state);
int cmp_mem(uint8_t *memA, uint8_t *memB);
int cmp_states(CPU_STATE *cpu_stateA, CPU_STATE *cpu_stateB);

void print_state_diff(FILE *log, CPU_STATE *expected, CPU_STATE *actual);
void print_mem_diff(FILE *log, uint8_t *expected, uint8_t *actual);
void print_failures(int* results);

int run_tests(cJSON *tests_json, FILE *log);
int* run_suite(const char *path);

#endif