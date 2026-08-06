#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#include "memory.h"

// =------ CPU ------=

typedef struct {
    // Registers
    uint16_t    PC;     // program counter
    uint8_t     SP;     // stack pointer
    uint8_t     AC;     // accumulator
    uint8_t     IX;     // index X (X)
    uint8_t     IY;     // index Y (Y)

    // Status flags
    bool N, V, B, D, I, Z, C;      
    // Status register:
    // 7  bit  0
    // ---- ----
    // NV1B DIZC
    // |||| ||||
    // |||| |||+- 0 Carry
    // |||| ||+-- 1 Zero
    // |||| |+--- 2 Interrupt Disable
    // |||| +---- 3 Decimal
    // |||+------ 4 Break
    // ||+------- 5 (No CPU effect; always pushed as 1)
    // |+-------- 6 Overflow
    // +--------- 7 Negative
    //
    // from: https://www.nesdev.org/wiki/Status_flags    

    uint8_t     opcode;
    uint8_t     fetched;
    uint16_t    abs_addr; // absolute address
    uint16_t    rel_addr; // relative address. used for jumps

    // Emulation helpers
    bool halt_on_brk;     // signal cpu should stop on brk
    bool halted;          // indicate whether CPU is halted
} CPU;

// =------ fetch ------=

void fetchval(CPU *cpu);

// =------ flags ------=

void setN(CPU *cpu, bool cond);
void setV(CPU *cpu, bool cond);
void setB(CPU *cpu, bool cond);
void setD(CPU *cpu, bool cond);
void setI(CPU *cpu, bool cond);
void setZ(CPU *cpu, bool cond);
void setC(CPU *cpu, bool cond);

// =------ addressing modes ------=
// 13 in total

void imp(CPU *cpu);     // implied
void acc(CPU *cpu);     // accumulator
void imm(CPU *cpu);     // immediate
void zp(CPU *cpu);      // zero page
void zpx(CPU *cpu);     // zero page X
void zpy(CPU *cpu);     // zero page Y
void abso(CPU *cpu);    // absolute
void rel(CPU *cpu);     // relative
void absx(CPU *cpu);    // absolute X
void absy(CPU *cpu);    // absolute Y
void ind(CPU *cpu);     // indirect
void indx(CPU *cpu);    // indirect X
void indy(CPU *cpu);    // indirect Y

// =------ instruction set ------=
// from: https://6502.org/users/obelisk/6502/instructions.html
// only legal instructions (56)

// Load/Store operations
void lda(CPU *cpu);
void ldx(CPU *cpu);
void ldy(CPU *cpu);
void sta(CPU *cpu);
void stx(CPU *cpu);
void sty(CPU *cpu);

// Register transfers
void tax(CPU *cpu);
void tay(CPU *cpu);
void txa(CPU *cpu);
void tya(CPU *cpu);

// Stack operations
void tsx(CPU *cpu);
void txs(CPU *cpu);
void pha(CPU *cpu);
void php(CPU *cpu);
void pla(CPU *cpu);
void plp(CPU *cpu);

// Logical
void and(CPU *cpu);
void eor(CPU *cpu);
void ora(CPU *cpu);
void bit(CPU *cpu);

// Arithmetic
void adc(CPU *cpu);
void sbc(CPU *cpu);
void cmp(CPU *cpu);
void cpx(CPU *cpu);
void cpy(CPU *cpu);

// Increments & decrements
void inc(CPU *cpu);
void inx(CPU *cpu);
void iny(CPU *cpu);
void dec(CPU *cpu);
void dex(CPU *cpu);
void dey(CPU *cpu);

// Shifts
void asl(CPU *cpu);
void lsr(CPU *cpu);
void rol(CPU *cpu);
void ror(CPU *cpu);

// Jumps & calls
void jmp(CPU *cpu);
void jsr(CPU *cpu);
void rts(CPU *cpu);

// Branches
void bcc(CPU *cpu);
void bcs(CPU *cpu);
void beq(CPU *cpu);
void bmi(CPU *cpu);
void bne(CPU *cpu);
void bpl(CPU *cpu);
void bvc(CPU *cpu);
void bvs(CPU *cpu);

// Status flag changes
void clc(CPU *cpu);
void cld(CPU *cpu);
void cli(CPU *cpu);
void clv(CPU *cpu);
void sec(CPU *cpu);
void sed(CPU *cpu);
void sei(CPU *cpu);

// System functions
void brk(CPU *cpu);
void nop(CPU *cpu);
void rti(CPU *cpu);

// Dummy operation for unsuported instruction
void vvv(CPU *cpu);

// =------ execution & interrupts ------=
void reset(CPU *cpu);
void nmi(CPU *cpu);
void irq(CPU *cpu);
void execute_instruction(CPU *cpu);

#endif