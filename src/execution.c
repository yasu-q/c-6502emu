#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "cpu.h"
#include "memory.h"

static const char* ops_table[256];

void clear_screen() {
    printf("\033[H\033[2J");
    fflush(stdout);
}

void print_cursor() {
    printf(">> ");
    fflush(stdout);
}

void print_cpu_state(CPU *cpu) {
    printf("PC: 0x%04X\n", cpu->PC);
    printf("SP: 0x%02X\n", cpu->SP);
    printf("AC: 0x%02X\n", cpu->AC);
    printf("IX: 0x%02X\n", cpu->IX);
    printf("IY: 0x%02X\n", cpu->IY);
    printf("flags:\n");
    printf("N = %d | V = %d | B = %d | D = %d\n",
            cpu->N, cpu->V, cpu->B, cpu->D);
    printf("I = %d | Z = %d | C = %d\n",
            cpu->I, cpu->Z, cpu->C);
}

void print_stack(CPU *cpu) {
    uint16_t row_count = 16;
    uint16_t col_count = 16;
    uint16_t addr = 0;

    printf("Stack (from $0100 to $01FF):\n");
    printf("\n");

    // Lowbyte columns
    printf("    ");
    for (uint16_t col = 0; col < col_count; col++) {
        printf("%02X ", col);   
    }
    printf("\n\n");

    // Rows
    for (uint16_t row = 0; row < row_count; row++) {
        printf("%01X0  ", row);
        for (uint16_t col = 0; col < col_count; col++) {
            addr = STACK_OFFSET + (row * 16) + col;
            printf("%02X%s", readmemory(addr), (col == 15) ? "" : " ");
        }
        printf("\n");
    }

    printf("\n");
    printf("SP register points to $%04X\n", (uint16_t)(STACK_OFFSET + cpu->SP));
}

void print_stack_and_cpu(CPU *cpu) {
    uint16_t row_count = 16;
    uint16_t col_count = 16;
    uint16_t addr = 0;

    char bufs[14][32];      
    const char *cpu_lines[18];

    snprintf(bufs[0],  sizeof(bufs[0]),  "PC: 0x%04X", cpu->PC);
    snprintf(bufs[1],  sizeof(bufs[1]),  "SP: 0x%02X",  cpu->SP);
    snprintf(bufs[2],  sizeof(bufs[2]),  "AC: 0x%02X",  cpu->AC);
    snprintf(bufs[3],  sizeof(bufs[3]),  "IX: 0x%02X",  cpu->IX);
    snprintf(bufs[4],  sizeof(bufs[4]),  "IY: 0x%02X",  cpu->IY);
    snprintf(bufs[5],  sizeof(bufs[5]),  " ");  // blank line
    snprintf(bufs[6],  sizeof(bufs[6]),  "Flags:");
    snprintf(bufs[7],  sizeof(bufs[7]),  "N = %d", cpu->N);
    snprintf(bufs[8],  sizeof(bufs[8]),  "V = %d", cpu->V);
    snprintf(bufs[9],  sizeof(bufs[9]),  "B = %d", cpu->B);
    snprintf(bufs[10], sizeof(bufs[10]), "D = %d", cpu->D);
    snprintf(bufs[11], sizeof(bufs[11]), "I = %d", cpu->I);
    snprintf(bufs[12], sizeof(bufs[12]), "Z = %d", cpu->Z);
    snprintf(bufs[13], sizeof(bufs[13]), "C = %d", cpu->C);

    for (int i = 0; i < 18; i++)
        cpu_lines[i] = (i < 14) ? bufs[i] : "";

    printf("Stack (from $0100 to $01FF)");
    printf("%27sCPU State", "");
    printf("\n\n");

    printf("    ");
    for (uint16_t col = 0; col < col_count; col++) {
        (col != col_count - 1) ? printf("%02X ", col) : printf("%02X", col);
    }
    printf("%3s", "");
    printf("%s\n", cpu_lines[0]);
    printf("%54s", "");
    printf("%s\n", cpu_lines[1]);

    for (uint16_t row = 0; row < row_count; row++) {
        printf("%01X0  ", row);
        for (uint16_t col = 0; col < col_count; col++) {
            addr = STACK_OFFSET + (row * 16) + col;
            printf("%02X%s", readmemory(addr), (col == 15) ? "" : " ");
        }
        printf("   %s\n", cpu_lines[row + 2]);
    }

    printf("\n");
    printf("SP register points to $%04X\n", (uint16_t)(STACK_OFFSET + cpu->SP));
}

void print_mem_page(CPU *cpu, uint8_t page) {
    uint16_t row_count = 16;
    uint16_t col_count = 16;
    uint16_t addr = 0;
    uint16_t page_addr = ((uint16_t)page) << 8;

    printf("Page 0x%02X\n", page);
    printf("\n");

    printf("    ");
    for (uint16_t col = 0; col < col_count; col++) {
        printf("%02X ", col);   // lowbyte columns
    }
    printf("\n\n");

    for (uint16_t row = 0; row < row_count; row++) {
        printf("%01X0  ", row);
        for (uint16_t col = 0; col < col_count; col++) {
            addr = page_addr + (row * 16) + col;
            printf("%02X%s", readmemory(addr), (col == 15) ? "" : " ");
        }
        printf("\n");
    }
}

// Will not reset CPU. Only sets the halt_on_brk flag
uint32_t execute_to_brk(CPU *cpu) {
    uint32_t instructions_executed = 0;
    cpu->halt_on_brk = true;

    while (!cpu->halted) {
        execute_instruction(cpu);
        instructions_executed += 1;
    }

    return instructions_executed;
}

uint32_t execute_to_brk_stepped(CPU *cpu) {
    uint32_t instructions_executed = 0;
    bool end = false;
    bool exit = false;
    char buf[64];

    long instruction_to_execute = 0;
    char *endpt = NULL;

    cpu->halt_on_brk = true;

    print_stack_and_cpu(cpu);
    printf("Instructions executed: %u\n", instructions_executed);
    printf("\nPress ENTER to step. Enter 'end' to execute until BRK or 'exit' to quit.\n");
    printf("Enter a number to execute that many instructions or a hex page like 0xFF.\n");
    print_cursor();

    while (!cpu->halted && !exit) {
        if (!end && instruction_to_execute == 0) {
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';     // strip trailing newline

            if (strncmp(buf, "end", 3) == 0) {
                end = true;
            } else if (buf[0] == '\0') {
                instruction_to_execute = 1;
            } else if (strncmp(buf, "exit", 3) == 0) {
                exit = true;
            } else if (buf[0] == '0' && (buf[1] == 'x' || buf[1] == 'X')) {
                long page = strtol(buf, &endpt, 16);
                if (endpt != buf) {
                    if (page >= 0 && page <= UINT8_MAX) {
                        clear_screen();
                        print_mem_page(cpu, (uint8_t)page);
                        printf("\nInstructions executed: %u\n", instructions_executed);
                        instruction_to_execute = 0;
                    } else {
                        printf("page must be between 0x00 and 0xFF\n");
                    }
                } else {
                    printf("invalid page input\n");
                }
            } else {
                instruction_to_execute = strtol(buf, &endpt, 10);
                if (endpt != buf) {
                    printf("number input: %ld\n", instruction_to_execute);
                }
            }
        }

        if (!end && instruction_to_execute == 0) {
            if (!cpu->halted) {
                printf("\nPress ENTER to step. Enter 'end' to execute until BRK or 'exit' to quit.\n");
                printf("Enter a number to execute that many instructions or a hex page like 0xFF.\n");
                print_cursor();
            }
            continue;
        }

        execute_instruction(cpu);
        instructions_executed += 1;

        clear_screen();
        print_stack_and_cpu(cpu);
        printf("Opcode: %s\n", ops_table[cpu->opcode]);
        printf("Instructions executed: %u\n", instructions_executed);
        if (!end && (instruction_to_execute - 1) <= 0 && !cpu->halted) {
            printf("\nPress ENTER to step. Enter 'end' to execute until BRK or 'exit' to quit.\n");
            printf("Enter a number to execute that many instructions or a hex page like 0xFF.\n");
            print_cursor();
        } else {
            printf("\n");
        }
        if (instruction_to_execute > 0) {
            instruction_to_execute -= 1;
        }
    }

    if (!exit) {
        printf("BRK called after %u instructions\n", instructions_executed);
    } else {
        printf("\n");
    }

    // Inspect memory after brk
    while (!exit) {
        printf("BRK Reached. Enter a hex page like 0xFF to inspect memory or 'exit' to quit\n");
        print_cursor();
        fgets(buf, sizeof(buf), stdin);
        buf[strcspn(buf, "\n")] = '\0';

        if (buf[0] == '0' && (buf[1] == 'x' || buf[1] == 'X')) {
            long page = strtol(buf, &endpt, 16);
            if (endpt != buf) {
                if (page >= 0 && page <= UINT8_MAX) {
                    clear_screen();
                    print_mem_page(cpu, (uint8_t)page);
                    printf("\nInstructions executed: %u\n", instructions_executed);
                    instruction_to_execute = 0;
                } else {
                    printf("page must be between 0x00 and 0xFF\n");
                }
            }
        } else if (strncmp(buf, "exit", 3) == 0) {
            exit = true;
        }
    }

    return instructions_executed;
}

int main(int argc, char **argv) {
    CPU cpu;
    int bytes_loaded = 0;

    // Load program into memory
    if (argc == 2) {
        printf("loading %s into memory\n", argv[1]);
        bytes_loaded = loadmemory(argv[1]);
        if (bytes_loaded < 0) {
            printf("failed to load program\n");
            return 1;
        }
        printf("%d bytes read. %s successfully loaded at 0x%04X\n", 
                bytes_loaded, argv[1], PROGRAM_LOAD_ADDR);
    } else {
        printf("usage: %s <program-to-execute>\n", argv[0]);
        return 1;
    }

    // Execute
    reset(&cpu);
    printf("\npress ENTER to begin exeuction\n");
    printf("   note execution will continue indefinitely unless BRK is called\n");
    while(getchar() != '\n');
    clear_screen();
    uint32_t instructions_executed = execute_to_brk_stepped(&cpu);
    printf("\nCPU executed %u instructions\n", instructions_executed);

    return 0;
}

// Instructions lookup table
// from: https://github.com/ivop/fake6502/

static const char *ops_table[256] = {
//     0      1      2      3      4      5      6      7      8      9      A      B      C      D      E      F
    "brk", "ora", "vvv", "vvv", "nop", "ora", "asl", "vvv", "php", "ora", "asl", "vvv", "nop", "ora", "asl", "vvv", // 0
    "bpl", "ora", "vvv", "vvv", "nop", "ora", "asl", "vvv", "clc", "ora", "nop", "vvv", "nop", "ora", "asl", "vvv", // 1
    "jsr", "and", "vvv", "vvv", "bit", "and", "rol", "vvv", "plp", "and", "rol", "vvv", "bit", "and", "rol", "vvv", // 2
    "bmi", "and", "vvv", "vvv", "nop", "and", "rol", "vvv", "sec", "and", "nop", "vvv", "nop", "and", "rol", "vvv", // 3
    "rti", "eor", "vvv", "vvv", "nop", "eor", "lsr", "vvv", "pha", "eor", "lsr", "vvv", "jmp", "eor", "lsr", "vvv", // 4
    "bvc", "eor", "vvv", "vvv", "nop", "eor", "lsr", "vvv", "cli", "eor", "nop", "vvv", "nop", "eor", "lsr", "vvv", // 5
    "rts", "adc", "vvv", "vvv", "nop", "adc", "ror", "vvv", "pla", "adc", "ror", "vvv", "jmp", "adc", "ror", "vvv", // 6
    "bvs", "adc", "vvv", "vvv", "nop", "adc", "ror", "vvv", "sei", "adc", "nop", "vvv", "nop", "adc", "ror", "vvv", // 7
    "nop", "sta", "nop", "vvv", "sty", "sta", "stx", "vvv", "dey", "nop", "txa", "vvv", "sty", "sta", "stx", "vvv", // 8
    "bcc", "sta", "vvv", "vvv", "sty", "sta", "stx", "vvv", "tya", "sta", "txs", "vvv", "vvv", "sta", "vvv", "vvv", // 9
    "ldy", "lda", "ldx", "vvv", "ldy", "lda", "ldx", "vvv", "tay", "lda", "tax", "vvv", "ldy", "lda", "ldx", "vvv", // A
    "bcs", "lda", "vvv", "vvv", "ldy", "lda", "ldx", "vvv", "clv", "lda", "tsx", "vvv", "ldy", "lda", "ldx", "vvv", // B
    "cpy", "cmp", "nop", "vvv", "cpy", "cmp", "dec", "vvv", "iny", "cmp", "dex", "vvv", "cpy", "cmp", "dec", "vvv", // C
    "bne", "cmp", "vvv", "vvv", "nop", "cmp", "dec", "vvv", "cld", "cmp", "nop", "vvv", "nop", "cmp", "dec", "vvv", // D
    "cpx", "sbc", "nop", "vvv", "cpx", "sbc", "inc", "vvv", "inx", "sbc", "nop", "sbc", "cpx", "sbc", "inc", "vvv", // E
    "beq", "sbc", "vvv", "vvv", "nop", "sbc", "inc", "vvv", "sed", "sbc", "nop", "vvv", "nop", "sbc", "inc", "vvv"  // F
};