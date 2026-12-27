#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

#include "memory.h"

static uint8_t memory[MAX_ADDR] = {0};  // zero memory

uint8_t readmemory(uint16_t addr) {
    return memory[addr];
}

void writememory(uint16_t addr, uint8_t val) {
    memory[addr] = val;
}

int loadmemory(const char *file_name) {
    long file_size = 0;
    long max_bytes = 0;
    long bytes_to_load = 0;
    size_t bytes_read = 0;

    // Open file and get size in bytes
    FILE *file = fopen(file_name, "rb");
    if (file == NULL) {
        perror("file open: ");
        return -1;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        perror("file seek: ");
        fclose(file);
        return -1;
    }
    file_size = ftell(file);
    if (file_size < 0) {
        perror("file tell: ");
        fclose(file);
        return -1;
    }
    rewind(file);

    max_bytes = MAX_ADDR - PROGRAM_LOAD_ADDR;
    bytes_to_load = file_size;
    // Check if the file is too large to fit in the available space
    if (bytes_to_load > max_bytes) {
        fprintf(stderr, "WARNING: Binary file exceeds available memory. Only the first %ld bytes were loaded.\n", max_bytes);
        bytes_to_load = max_bytes;
    }
    // Read file and load into memory offset by PROGRAM_LOAD_ADDR
    bytes_read = fread(memory + PROGRAM_LOAD_ADDR, 1, (size_t)bytes_to_load, file);
    fclose(file);

    if (bytes_read != (size_t)bytes_to_load) {
        perror("file read: ");
        return -1;
    }

    // Write the program start address to the reset vector's location
    // The 6502's ROM is usually 32kb and sits between 0x8000 and 0xFFFF
    writememory(RESET_VEC_0, (uint8_t)(PROGRAM_LOAD_ADDR & 0x00FF));        // lowbyte
    writememory(RESET_VEC_1, (uint8_t)((PROGRAM_LOAD_ADDR >> 8) & 0x00FF)); // highbyte

    return (int)bytes_read;
}

// Return allocated current snapshot of memory
uint8_t *cpy_mem(void) {
    uint8_t *cpy = malloc(sizeof(memory));
    if (cpy) memcpy(cpy, memory, sizeof(memory));
    return cpy;   // caller checks for NULL and frees
}

void zero_mem(void) {
    memset(memory, 0, sizeof(memory));
}

void fill_mem(uint8_t *buf, size_t size) {
    if (!buf) {
        fprintf(stderr, "buf was NULL\n");
        return;
    }
    if (size > MAX_ADDR) {
        fprintf(stderr, "can't fill memory beyond 64 KiB\n");
        return;
    }
    memcpy(memory, buf, size);
}