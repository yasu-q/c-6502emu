// assemble with disable_decimal = 1
// https://github.com/Klaus2m5/6502_65C02_functional_tests
#include <stdint.h>
#include <stdio.h>

#include "cpu.h"
#include "memory.h"

#define BIN_PATH "6502_65C02_functional_tests/6502_functional_test.bin"
#define START_ADDR 0x0400
#define SUCCESS_ADDR 0x336D     
#define TEST_CASE_ADDR 0x0200   // number of the test currently running
#define MAX_INSTRUCTIONS 100000000UL // prevent infinite loops

static int load_image(const char *file_name) {
    static uint8_t prog[MAX_ADDR];

    FILE *file = fopen(file_name, "rb");
    if (!file) {
        fprintf(stderr, "could not open file");
        return -1;
    }

    size_t size = fread(prog, 1, sizeof(prog), file);
    int failed = ferror(file);
    fclose(file);
    if (failed || size == 0) {
        fprintf(stderr, "could not read %s\n", file_name);
        return -1;
    }

    zero_mem();
    size_t start = MAX_ADDR - size;
    for (size_t i = 0; i < size; i += 1) {
        writememory((uint16_t)(start + i), prog[i]);
    }

    return 0;
}

int main() {
    CPU cpu;

    if (load_image(BIN_PATH) != 0) {
        return 1;
    }

    reset(&cpu);            // halt_on_brk off
    cpu.PC = START_ADDR;    // not the reset vector

    unsigned long count = 0;
    uint16_t old_pc = 0;
    do {
        old_pc = cpu.PC;
        execute_instruction(&cpu);
        count += 1;
    } while (cpu.PC != old_pc && count < MAX_INSTRUCTIONS);  // a jump to itself is a trap

    int passed = cpu.PC == old_pc && cpu.PC == SUCCESS_ADDR;

    printf("%s after %lu instructions\n", passed ? "PASSED" : "FAILED", count);
    if (!passed) {
        printf("%s at PC 0x%04X, test case 0x%02X\n",
               cpu.PC == old_pc ? "trapped" : "instruction limit hit",
               cpu.PC, readmemory(TEST_CASE_ADDR));
        printf("AC 0x%02X IX 0x%02X IY 0x%02X SP 0x%02X\n", cpu.AC, cpu.IX, cpu.IY, cpu.SP);
        printf("N %d V %d D %d I %d Z %d C %d\n", cpu.N, cpu.V, cpu.D, cpu.I, cpu.Z, cpu.C);
    }

    return passed ? 0 : 1;
}
