#include <cjson/cJSON.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "sst.h"
#include "memory.h"
#include "cpu.h"

int main() {
    char *file_test = NULL;
    load_file(&file_test, "65x02/6502/v1/00.json");

    cJSON *json = cJSON_Parse(file_test);
    printf("%s", cJSON_Print(json));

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

void testjson(cJSON *json) {
    cJSON *test_json = NULL;

    cJSON_ArrayForEach(test_json, json) {
        TEST test;
        fill_test(test_json, &test);
    }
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

int fill_test(cJSON *test_json, TEST *test) {
    if (!test_json) {   
        fprintf(stderr, "test_json NULL\n");
        return -1;
    }

    cJSON *name = cJSON_GetObjectItemCaseSensitive(test_json, "name");       // name of test
    cJSON *initial = cJSON_GetObjectItemCaseSensitive(test_json, "initial"); // initial state
    cJSON *final = cJSON_GetObjectItemCaseSensitive(test_json, "final");     // final state

    test->name = name->valuestring;
    fill_cpu_state(initial, &test->initial_cpu_state);
    fill_cpu_state(final, &test->final_cpu_state);

    // Memory
    cJSON *init_mem = cJSON_GetObjectItemCaseSensitive(initial, "ram");
    cJSON *final_mem = cJSON_GetObjectItemCaseSensitive(final, "ram");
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
    test->final_mem = cpy_mem();

    zero_mem();
    return 1;
}

void run_test(cJSON *tests_json) {
    cJSON *test_json = NULL;

    cJSON_ArrayForEach(test_json, tests_json) {
        TEST test;
        fill_test(test_json, &test);

        CPU cpu;
        reset(&cpu);
        fill_mem(test.initial_mem, MAX_ADDR);

        execute_instruction(&cpu);
    }   
}