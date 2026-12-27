#ifndef SST_H
#define SST_H

#include <stdint.h>
#include <cjson/cJSON.h>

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
    uint8_t *initial_mem;
    uint8_t *final_mem;
} TEST;

int load_file(char** str, const char* file_name);
void testjson(cJSON *json);
int fill_cpu_state(cJSON *state_json, CPU_STATE *cpu_state);
int fill_test(cJSON *test_json, TEST *test);
void run_tests(cJSON *tests_json);

#endif