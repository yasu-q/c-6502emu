#include <cjson/cJSON.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "sst.h"
#include "memory.h"
#include "cpu.h"

#define TEST_COUNT 256
#define LOG_PATH "test/log/results.log"

static const int official_table[256];   // defined at the bottom

int main() {
    int* results = run_suite("65x02/nes6502/v1/");
    print_failures(results);

    return 0;
}

// NULL terminates the string
int load_file(char** str, const char* file_name) {
    FILE *file = fopen(file_name, "rb");
    if (!file) {
        perror("could not open file");
        return -1;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        fprintf(stderr, "could not fseek file\n");
        return -1;
    }

    int len = ftell(file);
    if (len < 0) {
        fclose(file);
        fprintf(stderr, "could not ftell file\n");
        return -1;
    }
    rewind(file);

    char *buf = malloc((size_t)len + 1);
    if (!buf) {
        fclose(file);
        fprintf(stderr, "could not allocate buffer\n");
        return -1;
    }

    size_t bytes_read = fread(buf, 1, (size_t)len, file);
    buf[bytes_read] = '\0';

    if (bytes_read < (size_t)len) {
        printf("WARNING: did not read entire file's contents\n");
    }

    fclose(file);
    *str = buf;

    return bytes_read;
}

int fill_cpu_state(cJSON *state_json, CPU_STATE *cpu_state) {
    if (state_json == NULL) {
        fprintf(stderr, "state was NULL\n");
        return -1;
    }

    cJSON *pc = cJSON_GetObjectItemCaseSensitive(state_json, "pc");
    cJSON *s  = cJSON_GetObjectItemCaseSensitive(state_json, "s");
    cJSON *a  = cJSON_GetObjectItemCaseSensitive(state_json, "a");
    cJSON *x  = cJSON_GetObjectItemCaseSensitive(state_json, "x");
    cJSON *y  = cJSON_GetObjectItemCaseSensitive(state_json, "y");
    cJSON *p  = cJSON_GetObjectItemCaseSensitive(state_json, "p");   

    cpu_state->PC = pc->valueint;
    cpu_state->SP = s->valueint;
    cpu_state->AC = a->valueint;
    cpu_state->IX = x->valueint;
    cpu_state->IY = y->valueint;
    cpu_state->PR = p->valueint;

    return 1;
}

// Will reset memory contents
int fill_test(cJSON *test_json, TEST *test) {
    if (!test_json) {   
        fprintf(stderr, "test_json NULL\n");
        return -1;
    }

    cJSON *name = cJSON_GetObjectItemCaseSensitive(test_json, "name");       // name of test
    cJSON *initial = cJSON_GetObjectItemCaseSensitive(test_json, "initial"); // initial state
    cJSON *targ = cJSON_GetObjectItemCaseSensitive(test_json, "final");     // final state

    test->name = name->valuestring;
    fill_cpu_state(initial, &test->initial_cpu_state);
    fill_cpu_state(targ, &test->targ_state);

    // Memory
    cJSON *init_mem = cJSON_GetObjectItemCaseSensitive(initial, "ram");
    cJSON *final_mem = cJSON_GetObjectItemCaseSensitive(targ, "ram");
    cJSON *pair = NULL;

    zero_mem(); 
    cJSON_ArrayForEach(pair, init_mem) {
        int addr = cJSON_GetArrayItem(pair, 0)->valueint;
        int val  = cJSON_GetArrayItem(pair, 1)->valueint;
        writememory(addr, val);
    }
    test->initial_mem = cpy_mem();

    zero_mem(); 
    cJSON_ArrayForEach(pair, final_mem) {
        int addr = cJSON_GetArrayItem(pair, 0)->valueint;
        int val  = cJSON_GetArrayItem(pair, 1)->valueint;
        writememory(addr, val);
    }
    test->targ_mem = cpy_mem();

    zero_mem();
    return 1;
}

int cpy_flags(CPU *cpu, CPU_STATE *cpu_state) {
     if (!cpu || !cpu_state) {
        fprintf(stderr, "cpu or cpu_state NULL\n");
        return -1;
    }   

    // Watch out for overflow
    uint8_t status_reg = cpu_state->PR;

    cpu->N = status_reg & (1 << 7);
    cpu->V = status_reg & (1 << 6);
    cpu->B = status_reg & (1 << 4);
    cpu->D = status_reg & (1 << 3);
    cpu->I = status_reg & (1 << 2);
    cpu->Z = status_reg & (1 << 1);
    cpu->C = status_reg & 1;

    return 1;
}

int cpy_cpu_state(CPU *cpu, CPU_STATE *cpu_state) {
    if (!cpu || !cpu_state) {
        fprintf(stderr, "cpu or cpu_state NULL\n");
        return -1;
    }

    cpu->PC = cpu_state->PC;
    cpu->SP = cpu_state->SP;
    cpu->AC = cpu_state->AC;
    cpu->IX = cpu_state->IX;
    cpu->IY = cpu_state->IY;

    cpy_flags(cpu, cpu_state);

    return 1;
}

int cpy_flags_cts(CPU_STATE *cpu_state, CPU *cpu) {
     if (!cpu || !cpu_state) {
        fprintf(stderr, "cpu or cpu_state NULL\n");
        return -1;
    }   

    uint8_t status_reg =  
        (cpu->N << 7) |
        (cpu->V << 6) | 
        (1 << 5)      | // Unused flag
        (0 << 4)      | // Set break to 0
        (cpu->D << 3) | 
        (cpu->I << 2) |
        (cpu->Z << 1) | 
        cpu->C;    


    cpu_state->PR = status_reg;

    return 1;
}

int cpy_cpu_state_cts(CPU_STATE *cpu_state, CPU *cpu) {
    if (!cpu || !cpu_state) {
        fprintf(stderr, "cpu or cpu_state NULL\n");
        return -1;
    }

    cpu_state->PC = cpu->PC;
    cpu_state->SP = cpu->SP;
    cpu_state->AC = cpu->AC;
    cpu_state->IX = cpu->IX;
    cpu_state->IY = cpu->IY;

    cpy_flags_cts(cpu_state, cpu);

    return 1;
}

// ASSUMES BOTH HAVE SIZE OF MAX_ADDR
int cmp_mem(uint8_t *memA, uint8_t *memB) {
    int equal = 1;

    for (int i = 0; i < MAX_ADDR; i += 1) {
        equal = memA[i] == memB[i];
        if (!equal) break;
    }

    return equal;
}

int cmp_states(CPU_STATE *cpu_stateA, CPU_STATE *cpu_stateB) {
    int equal = 1;

    equal = cpu_stateA->PC == cpu_stateB->PC &&
            cpu_stateA->SP == cpu_stateB->SP &&
            cpu_stateA->AC == cpu_stateB->AC &&
            cpu_stateA->IX == cpu_stateB->IX &&
            cpu_stateA->IY == cpu_stateB->IY &&
            (cpu_stateA->PR & 0xCF) == (cpu_stateB->PR & 0xCF);

    return equal;
}

void print_state_diff(FILE *log, CPU_STATE *expected, CPU_STATE *actual) {
    if (!expected || !actual) {
        fprintf(stderr, "expected or actual NULL\n");
        return;
    }

    fprintf(log, "register mismatch:\n");
    if (expected->PC != actual->PC) {
        fprintf(log, "   EXPECTED PC: %d | ", expected->PC);
        fprintf(log ,"ACTUAL: %d\n", actual->PC);
    }
    if (expected->SP != actual->SP) {
        fprintf(log, "   EXPECTED SP: %d | ", expected->SP);
        fprintf(log, "ACTUAL: %d\n", actual->SP);
    }
    if (expected->AC != actual->AC) {
        fprintf(log, "   EXPECTED AC: %d | ", expected->AC);
        fprintf(log, "ACTUAL: %d\n", actual->AC);
    }
    if (expected->IX != actual->IX) {
        fprintf(log, "   EXPECTED IX: %d | ", expected->IX);
        fprintf(log, "ACTUAL: %d\n", actual->IX);
    }
    if (expected->IY != actual->IY) {
        fprintf(log, "   EXPECTED IY: %d | ", expected->IY);
        fprintf(log, "ACTUAL: %d\n", actual->IY);
    }
    if ((expected->PR & 0xCF) != (actual->PR & 0xCF)) {
        fprintf(log, "   EXPECTED PR: %#x | ", expected->PR);
        fprintf(log, "ACTUAL: %#x\n", actual->PR);
    }
}

// ASSUMES BOTH HAVE SIZE OF MAX_ADDR
void print_mem_diff(FILE *log, uint8_t *expected, uint8_t *actual) {   
    if (!expected || !actual) {
        fprintf(stderr, "expected or actual NULL\n");
        return;
    }

    fprintf(log, "memory mismatch:\n");
    for (int i = 0; i < MAX_ADDR; i += 1) {
        if (expected[i] != actual[i]) {
            fprintf(log, "   EXPECTED: %#x | ", expected[i]);
            fprintf(log, "ACTUAL: %#x @ %#x\n", actual[i], i);
        }
    }
}

void print_failures(int* results) {
    int count = 0;
    printf("Failures:\n");
    for (int i = 0; i < TEST_COUNT; i += 1) {
        if (!results[i]) {
            count += 1;
            printf("   %02x.json \033[31m[FAILED]\033[0m\n", i);
        }
    }
    if (count == 0)  {
        printf("   no failures!\n");
    }
    printf("%d failures\n", count);
}

int run_tests(cJSON *tests_json, FILE *log){
    cJSON *test_json = NULL;
    int failure = 0;
    int log_max = 2;

    cJSON_ArrayForEach(test_json, tests_json) {
        TEST test;
        CPU cpu;
        int passed = 1;

        fill_test(test_json, &test);
        reset(&cpu);
        cpy_cpu_state(&cpu, &test.initial_cpu_state);
        fill_mem(test.initial_mem, MAX_ADDR);
        execute_instruction(&cpu);
        test.final_mem = cpy_mem();
        cpy_cpu_state_cts(&test.final_cpu_state, &cpu);

        // Comparison 
        passed = cmp_states(&test.final_cpu_state, &test.targ_state) &&
                 cmp_mem(test.final_mem, test.targ_mem);

        if (!passed) {
            if (log_max > 0) {
                print_state_diff(log, &test.targ_state, &test.final_cpu_state);
                print_mem_diff(log, test.targ_mem, test.final_mem);
            }
            log_max -= 1;
            failure = 1;
        }

        // Cleanup
        free(test.initial_mem);
        free(test.final_mem);
        free(test.targ_mem);
    }

    // Separate chunks in log file
    if (failure) {
        fprintf(log, "\n");
    }

    return !failure;
}

int* run_suite(const char* path) {  
    if (!path) {
        fprintf(stderr, "path was NULL\n");
        return NULL;
    }

    int* results = malloc(sizeof(int) * TEST_COUNT);
    if (!results) {
        fprintf(stderr, "could not malloc\n");
        return NULL;
    }

    FILE *log = fopen(LOG_PATH, "w"); // Delete previous log
    log = fopen(LOG_PATH, "a");       // Reopen with append
    if (log == NULL) {
        fprintf(stderr, "could initialize log\n");       
        return NULL;
    }

    printf("Running tests in %s\n", path);

    for (int i = 0; i <= 0xff; i += 1) {
        char full_path[512] = {0};
        char test_file[16] = {0};  
        char *json_contents = NULL;

        fprintf(log, "results of: %02x.json:\n", i);

        // Only test official instructions
        if (official_table[i]) {
            snprintf(test_file, sizeof(test_file), "%02x.json", i);
            strncat(full_path, path, strlen(path));
            strncat(full_path, test_file, strlen(test_file));

            load_file(&json_contents, full_path);
            cJSON *json = cJSON_Parse(json_contents);
            results[i] = run_tests(json, log); // Track whether all tests passed

            if (results[i]) {
                printf("   %02x.json \033[32m[PASSED]\033[0m\n", i);
                fprintf(log, "ALL PASSED\n\n");
            } else {
                printf("   %02x.json \033[31m[FAILED]\033[0m\n", i);
            }

            // Cleanup
            cJSON_Delete(json);
            free(json_contents);
        } else {
            results[i] = 2;
            printf("   %02x.json \033[33m[SKIPPED]\033[0m\n", i);
            fprintf(log, "(SKIPPED)\n\n");
        }
    }

    printf("Finished running tests in %s\n", path);
    fclose(log);

    return results;
}

// 1 = official instruction (or noop) | 0 = unsupported
static const int official_table[256] = {
//  0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 0, 1, 1, 0, // 0
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, // 1
    1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // 2
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, // 3
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // 4
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, // 5
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // 6
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, // 7
    0, 1, 0, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, // 8
    1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 0, 0, 1, 0, 0, // 9
    1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // A
    1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // B
    1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // C
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, // D
    1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, // E
    1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0  // F
};
