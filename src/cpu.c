#include <stdint.h>
#include <stdbool.h>

#include "cpu.h"
#include "memory.h"

static void (*addrmode_table[256])(CPU*);   // Addressing mode lookup table
static void (*ops_table[256])(CPU*);        // Instructions

// =------ misc ------=

void fetchval(CPU *cpu) {
    if (addrmode_table[cpu->opcode] != acc) {
        cpu->fetched = readmemory(cpu->abs_addr);
    } else {
        cpu->fetched = cpu->AC;
    }
}

// =------ flags ------=

void setN(CPU *cpu, bool cond) {
    cpu->N = cond;
}

void setV(CPU *cpu, bool cond) {
    cpu->V = cond;
}

void setB(CPU *cpu, bool cond) {
    cpu->B = cond;
}

void setD(CPU *cpu, bool cond) {
    cpu->D = cond;
}

void setI(CPU *cpu, bool cond) {
    cpu->I = cond;
}

void setZ(CPU *cpu, bool cond) {
    cpu->Z = cond;
}

void setC(CPU *cpu, bool cond) {
    cpu->C = cond;
}

// =------ addressing modes ------=
// Implementation based on: https://youtu.be/8XmxKPJDGU0?si=059JhX6Wof2H9TlL

void imp(CPU *cpu) {
    cpu->fetched = cpu->AC;
}

void acc(CPU *cpu) {
    cpu->fetched = cpu->AC;
}    

void imm(CPU *cpu) {
    cpu->abs_addr = cpu->PC; 
    cpu->PC += 1;

    // The next byte is the immediate operand value
}     

void zp(CPU *cpu)  {
    cpu->abs_addr = readmemory(cpu->PC);
    cpu->PC += 1;
    cpu->abs_addr &= 0x00FF;

    // Read from the zero page i.e. the first 2 bytes
    // of the address will be zero. We zero out the
    // absolute address by &ing it with 0x00FF
}     

void zpx(CPU *cpu) {
    cpu->abs_addr = readmemory(cpu->PC) + cpu->IX;
    cpu->PC += 1;
    cpu->abs_addr &= 0x00FF;    
    
    // Same idea as zero page, but we offset by
    // whatever is in the X register.
} 

void zpy(CPU *cpu) {
    cpu->abs_addr = readmemory(cpu->PC) + cpu->IY;
    cpu->PC += 1;
    cpu->abs_addr &= 0x00FF;    
    
    // Same as zero page X but, offset by Y instead 
    // of X
}

void abso(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    lowbyte = readmemory(cpu->PC);
    cpu->PC += 1;
    highbyte = readmemory(cpu->PC);
    cpu->PC += 1;

    cpu->abs_addr = lowbyte | (highbyte << 8);

    // Here, we are fetching a memory address which 
    // is 2 bytes long. Read the first byte into lowbyte,
    // read the second byte into highbyte, then combine 
    // the two by oring low and high with high << 8 bits
}

void rel(CPU *cpu) {
    cpu->rel_addr = readmemory(cpu->PC);
    cpu->PC += 1;

    if (cpu->rel_addr & 0x80) {
        cpu->rel_addr |= 0xFF00;
    }

    // If bit 7 is 1, extend it to a signed 16-bit
    // number with |= 0xFF (set upper bits to 1).
    // 0xFE becomes go back 2 while 0x02 becomes go
    // forward 2
}

void absx(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    lowbyte = readmemory(cpu->PC);
    cpu->PC += 1;
    highbyte = readmemory(cpu->PC);
    cpu->PC += 1;

    cpu->abs_addr = lowbyte | (highbyte << 8);
    cpu->abs_addr += cpu->IX;

    // Same idea as absolute (abso), but we offset
    // by the contents of the X register. There is a
    // clock cycle penalty if offsetting by X changes
    // pages, but this emulator does not care about
    // clock cycles so it is not considered.
}

void absy(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    lowbyte = readmemory(cpu->PC);
    cpu->PC += 1;
    highbyte = readmemory(cpu->PC);
    cpu->PC += 1;

    cpu->abs_addr = lowbyte | (highbyte << 8);
    cpu->abs_addr += cpu->IY;

    // Same idea as absolute (abso), but we offset
    // by the contents of the Y register
}

void ind(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;   
    uint16_t temp_addr = 0;

    lowbyte = readmemory(cpu->PC);
    cpu->PC += 1;
    highbyte = readmemory(cpu->PC);
    cpu->PC += 1;

    temp_addr = lowbyte | (highbyte << 8);
    if (lowbyte == 0x00FF) { // page wrap bug
        cpu->abs_addr = (readmemory(temp_addr)) 
                      | (readmemory(temp_addr & 0xFF00) << 8);
    } else {                // normal behavior
        cpu->abs_addr = (readmemory(temp_addr)) 
                      | (readmemory(temp_addr + 1) << 8);
    }

    // The next 2 bytes in memory correspond to a pointer.
    // Read 2 bytes into temp_addr. To then access the 
    // 2 bytes in memory, we read at temp_addr giving us
    // the lower byte, then we read at the following byte
    // by adding 1. Combine these into abs_addr. 
    // Visual:
    // 0xABCD
    //   ^
    //   temp_addr        readmemory(temp_addr) = 0xAB
    // 0xABCD
    //     ^ 
    //     temp_addr + 1  readmemory(temp_addr + 1) = 0xCD
    // 
    // The page wrap bug happens when then pointer's address 
    // points to a page boundry. Instead of advancing to the 
    // next page, we instead read memory from the same page but
    // wraped from the start. The high byte is fetched from
    // the same page at the start intead at the beggining of 
    // the next page
}

void indx(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;   
    uint16_t temp_addr = 0;

    // Only need to lower byte, so this is fine
    temp_addr = readmemory(cpu->PC);
    cpu->PC += 1;

    lowbyte = readmemory((uint16_t)(temp_addr + (uint16_t)cpu->IX) & 0x00FF); 
    highbyte = readmemory((uint16_t)(temp_addr + (uint16_t)cpu->IX + 1) & 0x00FF);

    cpu->abs_addr = lowbyte | (highbyte << 8);

    // Indirect X works like indirect, but pointers can only 
    // point to addresses in the zero page. This is why we need 
    // to & the offset address with 0x00FF to ensure we are 
    // reading  data from the zero page
}  

void indy(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;   
    uint16_t temp_addr = 0;

    temp_addr = readmemory(cpu->PC);
    cpu->PC += 1;

    lowbyte = readmemory(temp_addr & 0x00FF); 
    highbyte = readmemory((temp_addr + 1) & 0x00FF);

    cpu->abs_addr = lowbyte | (highbyte << 8);
    cpu->abs_addr += cpu->IY;

    // Different from indirect Y. Like indirect x, the pointer
    // should point to a location in the zero page, but instead
    // of adding the offset off the fetched address in the zero 
    // page, we instead the offset to the final absolute address. 
    // This may cross page boundries which cost extra clock cycles
    // but this emulator does not care about the clock.
}   


// =------ instruction set ------=

// Load/Store operations
void lda(CPU *cpu) {
    fetchval(cpu);
    cpu->AC = cpu->fetched;
    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}

void ldx(CPU *cpu) {
    fetchval(cpu);
    cpu->IX = cpu->fetched;
    setZ(cpu, cpu->IX == 0);
    setN(cpu, cpu->IX & (1 << 7));
}

void ldy(CPU *cpu) {
    fetchval(cpu);
    cpu->IY = cpu->fetched;
    setZ(cpu, cpu->IY == 0);
    setN(cpu, cpu->IY & (1 << 7));
}

void sta(CPU *cpu) {
    writememory(cpu->abs_addr, cpu->AC);
}

void stx(CPU *cpu) {
    writememory(cpu->abs_addr, cpu->IX);
}

void sty(CPU *cpu) {
    writememory(cpu->abs_addr, cpu->IY);
}

// Register transfers
void tax(CPU *cpu) {
    cpu->IX = cpu->AC;
    setZ(cpu, cpu->IX == 0);
    setN(cpu, cpu->IX & (1 << 7));
}

void tay(CPU *cpu) {
    cpu->IY = cpu->AC;
    setZ(cpu, cpu->IY == 0);
    setN(cpu, cpu->IY & (1 << 7));
}

void txa(CPU *cpu) {
    cpu->AC = cpu->IX;
    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}

void tya(CPU *cpu) {
    cpu->AC = cpu->IY;
    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}

// Stack operations
void tsx(CPU *cpu) {
    cpu->IX = cpu->SP;
    setZ(cpu, cpu->IX == 0);
    setN(cpu, cpu->IX & (1 << 7));   
}

void txs(CPU *cpu) {
    cpu->SP = cpu->IX;

    // Does not alter flags
}

void pha(CPU *cpu) {
    writememory(cpu->SP + STACK_OFFSET, cpu->AC);
    cpu->SP -= 1;
}

void php(CPU *cpu) {
    uint8_t status_reg = 
        (cpu->N << 7) |
        (cpu->V << 6) | 
        (1 << 5)      | // Unused flag
        (1 << 4)      | // Set break to 1
        (cpu->D << 3) | 
        (cpu->I << 2) |
        (cpu->Z << 1) | 
        cpu->C;         

    writememory(cpu->SP + STACK_OFFSET, status_reg);
    cpu->SP -= 1;

    // php pushes the break flag as 1 to the stack
}
 
void pla(CPU *cpu) {
    cpu->SP += 1;   // pop
    cpu->AC = readmemory(cpu->SP + STACK_OFFSET);

    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}
 
void plp(CPU *cpu) {
    uint8_t status_reg = 0;

    cpu->SP += 1;   // pop
    status_reg = readmemory(cpu->SP + STACK_OFFSET);

    cpu->N = status_reg & (1 << 7);
    cpu->V = status_reg & (1 << 6);
    cpu->B = status_reg & (1 << 4);
    cpu->D = status_reg & (1 << 3);
    cpu->I = status_reg & (1 << 2);
    cpu->Z = status_reg & (1 << 1);
    cpu->C = status_reg & 1;
}


// Logical
void and(CPU *cpu) {
    fetchval(cpu);
    cpu->AC &= cpu->fetched;

    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}

void eor(CPU *cpu) {
    fetchval(cpu);
    cpu->AC ^= cpu->fetched;
    
    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}

void ora(CPU *cpu) {
    fetchval(cpu);
    cpu->AC |= cpu->fetched;
     
    setZ(cpu, cpu->AC == 0);
    setN(cpu, cpu->AC & (1 << 7));
}

void bit(CPU *cpu) {
    uint8_t temp = 0;

    fetchval(cpu);
    temp = cpu->AC & cpu->fetched;

    setZ(cpu, (temp & 0x00FF) == 0x00);
    setN(cpu, cpu->fetched & (1 << 7));
    setV(cpu, cpu->fetched & (1 << 6));
}

// Arithmetic
void adc(CPU *cpu) {
    uint16_t sum = 0;
    uint8_t result = 0;

    fetchval(cpu);

    sum = (uint16_t)cpu->AC + (uint16_t)cpu->fetched + (uint16_t)cpu->C;
    result = (uint8_t)sum;

    setC(cpu, sum > 0xFF);
    setZ(cpu, result == 0);
    setN(cpu, result & (1 << 7));

    setV(cpu,
        ((~((uint16_t)cpu->AC ^ (uint16_t)cpu->fetched) &
          ((uint16_t)cpu->AC ^ (uint16_t)result) & 0x0080)) != 0);

    cpu->AC = result;

    // Note that this does not do decimal mode
}

void sbc(CPU *cpu) {
    uint16_t value = 0;
    uint16_t sum = 0;
    uint8_t result = 0;

    fetchval(cpu);

    value = (uint16_t)cpu->fetched ^ 0x00FF; // invert bottom 8 bits

    sum = (uint16_t)cpu->AC + value + (uint16_t)cpu->C;
    result = (uint8_t)sum;

    setC(cpu, sum > 0xFF);
    setZ(cpu, result == 0);
    setN(cpu, result & (1 << 7));

    setV(cpu, (sum ^ (uint16_t)cpu->AC) & (sum ^ value) & 0x0080);

    cpu->AC = result;
}

void cmp(CPU *cpu) {
    uint16_t temp = 0;

    fetchval(cpu);

    temp = (uint16_t)cpu->AC - (uint16_t)cpu->fetched;

    setC(cpu, cpu->AC >= cpu->fetched);
    setZ(cpu, (temp & 0x00FF) == 0);
    setN(cpu, temp & (1 << 7));

    // The subtraction is done with 16 bits to avoid overflow
    // issues
}

void cpx(CPU *cpu) {
    uint16_t temp = 0;

    fetchval(cpu);

    temp = (uint16_t)cpu->IX - (uint16_t)cpu->fetched;

    setC(cpu, cpu->IX >= cpu->fetched);
    setZ(cpu, (temp & 0x00FF) == 0);
    setN(cpu, temp & (1 << 7));
}

void cpy(CPU *cpu) {
    uint16_t temp = 0;

    fetchval(cpu);

    temp = (uint16_t)cpu->IY - (uint16_t)cpu->fetched;

    setC(cpu, cpu->IY >= cpu->fetched);
    setZ(cpu, (temp & 0x00FF) == 0);
    setN(cpu, temp & (1 << 7));
}

// Increments & decrements
void inc(CPU *cpu) {
    uint16_t increment = 0;

    fetchval(cpu);

    increment = (uint16_t)cpu->fetched + 1;
    writememory(cpu->abs_addr, increment & 0x00FF); // write back to same place

    setZ(cpu, (increment & 0x00FF) == 0);
    setN(cpu, increment & (1 << 7));

    // 16-bit addition is used to avoid overflow issues
}

void inx(CPU *cpu) {
    uint16_t increment = 0;

    increment = (uint16_t)cpu->IX + 1;
    cpu->IX = increment & 0x00FF;

    setZ(cpu, (increment & 0x00FF) == 0);
    setN(cpu, increment & (1 << 7));
}

void iny(CPU *cpu) {
    uint16_t increment = 0;

    increment = (uint16_t)cpu->IY + 1;
    cpu->IY = increment & 0x00FF;

    setZ(cpu, (increment & 0x00FF) == 0);
    setN(cpu, increment & (1 << 7));
}

void dec(CPU *cpu) {
    uint16_t increment = 0;

    fetchval(cpu);

    increment = (uint16_t)cpu->fetched - 1;
    writememory(cpu->abs_addr, increment & 0x00FF); // write back to same place

    setZ(cpu, (increment & 0x00FF) == 0);
    setN(cpu, increment & (1 << 7));
}
 
void dex(CPU *cpu) {
    uint16_t increment = 0;

    increment = (uint16_t)cpu->IX - 1;
    cpu->IX = increment & 0x00FF;

    setZ(cpu, (increment & 0x00FF) == 0);
    setN(cpu, increment & (1 << 7));
}

void dey(CPU *cpu) {
    uint16_t increment = 0;

    increment = (uint16_t)cpu->IY - 1;
    cpu->IY = increment & 0x00FF;

    setZ(cpu, (increment & 0x00FF) == 0);
    setN(cpu, increment & (1 << 7));
}

// Shifts
void asl(CPU *cpu) {
    uint16_t shifted = 0;

    fetchval(cpu);

    shifted = (uint16_t)cpu->fetched << 1;
    
    setC(cpu, (shifted & 0xFF00) > 0); 
    setZ(cpu, (shifted & 0x00FF) == 0);
    setN(cpu, shifted & (1 << 7));

    // Determine whether we should write to the accumulator
    // or to memmory depending on the addressing mode
    if (addrmode_table[cpu->opcode] == acc) { 
        cpu->AC = shifted & 0x00FF;
    } else { // write to memory
        writememory(cpu->abs_addr, shifted & 0x00FF);
    }
}

void lsr(CPU *cpu) {
    uint16_t shifted = 0;

    fetchval(cpu);

    shifted = (uint16_t)cpu->fetched >> 1;
    
    setC(cpu, cpu->fetched & 0x0001); 
    setZ(cpu, (shifted & 0x00FF) == 0);
    setN(cpu, shifted & (1 << 7));

    if (addrmode_table[cpu->opcode] == acc) { 
        cpu->AC = shifted & 0x00FF;
    } else { // write to memory
        writememory(cpu->abs_addr, shifted & 0x00FF);
    }
}

void rol(CPU *cpu) {
    uint16_t shifted = 0;

    fetchval(cpu);

    shifted = (uint16_t)cpu->fetched << 1 | cpu->C;
    
    setC(cpu, shifted & 0xFF00); 
    setZ(cpu, (shifted & 0x00FF) == 0);
    setN(cpu, shifted & (1 << 7));

    if (addrmode_table[cpu->opcode] == acc) { 
        cpu->AC = shifted & 0x00FF;
    } else { // write to memory
        writememory(cpu->abs_addr, shifted & 0x00FF);
    }
}

void ror(CPU *cpu) {
    uint16_t shifted = 0;

    fetchval(cpu);

    shifted = (uint16_t)cpu->fetched >> 1 | (cpu->C << 7);
    
    setC(cpu, cpu->fetched & 0x0001); 
    setZ(cpu, (shifted & 0x00FF) == 0);
    setN(cpu, shifted & (1 << 7));

    if (addrmode_table[cpu->opcode] == acc) { 
        cpu->AC = shifted & 0x00FF;
    } else { // write to memory
        writememory(cpu->abs_addr, shifted & 0x00FF);
    }
}

// Jumps & calls
void jmp(CPU *cpu) {
    cpu->PC = cpu->abs_addr;
}

void jsr(CPU *cpu) {
    cpu->PC -= 1;

    // Write program counter - 1 to stack. 16-bit so we 
    // need to write twice. First upper bits then lower
    writememory(cpu->SP + STACK_OFFSET, (cpu->PC >> 8) & 0x00FF);
    cpu->SP -= 1;
    writememory(cpu->SP + STACK_OFFSET, cpu->PC & 0x00FF);
    cpu->SP -= 1;

    // Set the program counter to the target mem addr
    cpu->PC = cpu->abs_addr; 
}

void rts(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    cpu->SP += 1;
    lowbyte = (uint16_t)readmemory(cpu->SP + STACK_OFFSET);
    cpu->SP += 1;
    highbyte = (uint16_t)readmemory(cpu->SP + STACK_OFFSET);

    cpu->PC = lowbyte | (highbyte << 8);
    cpu->PC += 1;
}

// Branches
static void branch_helper(CPU *cpu, bool cond) {
    if (cond) {
        cpu->abs_addr = cpu->PC + cpu->rel_addr;
        cpu->PC = cpu->abs_addr;
    }
}

void bcc(CPU *cpu) {
    branch_helper(cpu, !cpu->C);
}

void bcs(CPU *cpu) {
    branch_helper(cpu, cpu->C);
}

void beq(CPU *cpu) {
    branch_helper(cpu, cpu->Z);
}

void bmi(CPU *cpu) {
    branch_helper(cpu, cpu->N);
}

void bne(CPU *cpu) {
    branch_helper(cpu, !cpu->Z);
}

void bpl(CPU *cpu) {
    branch_helper(cpu, !cpu->N);
}

void bvc(CPU *cpu) {
    branch_helper(cpu, !cpu->V);
}

void bvs(CPU *cpu) {
    branch_helper(cpu, cpu->V);
}

// Status flag changes
void clc(CPU *cpu) {
    cpu->C = 0;
}

void cld(CPU *cpu) {
    cpu->D = 0;
}

void cli(CPU *cpu) {
    cpu->I = 0;
}

void clv(CPU *cpu) {
    cpu->V = 0;
}

void sec(CPU *cpu) {
    cpu->C = 1;
}

void sed(CPU *cpu) {
    cpu->D = 1;
}

void sei(CPU *cpu) {
    cpu->I = 1;
}

// System functions
void brk(CPU *cpu) {
    // "Notably, the return address that is pushed to the stack skips the 
    // byte after the BRK opcode. For this reason, BRK is often considered 
    // a 2-byte instruction with an unused immediate"
    // https://www.nesdev.org/wiki/Instruction_reference#BRK
    cpu->PC += 1;

    uint8_t status_reg =  
        (cpu->N << 7) |
        (cpu->V << 6) | 
        (1 << 5)      | // Unused flag
        (1 << 4)      | // Set break to 1
        (cpu->D << 3) | 
        (cpu->I << 2) |
        (cpu->Z << 1) | 
        cpu->C;         

    // Write program counter to the stack
    writememory(cpu->SP + STACK_OFFSET, (cpu->PC >> 8) & 0x00FF);
    cpu->SP -= 1;
    writememory(cpu->SP + STACK_OFFSET, cpu->PC & 0x00FF);
    cpu->SP -= 1;
    // Write status flag into stack
    writememory(cpu->SP + STACK_OFFSET, status_reg);
    cpu->SP -= 1;

    // Set to 1 after the old status flag is pushed onto the stack
    cpu->I = 1;

    // Load IRQ interrupt vector at FFFE FFFF into the PC
    cpu->PC = (uint16_t)readmemory(IRQ_VEC_0) 
            | ((uint16_t)readmemory(IRQ_VEC_1) << 8);

    if (cpu->halt_on_brk) {
        cpu->halted = 1;
    }
}

void nop(CPU *cpu) {
    // Do nothing
}

// Dummy operation
void vvv(CPU *cpu) {
    // do nothing?
}

void rti(CPU *cpu) {
    uint8_t status_reg = 0;
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    // Retrive status register from stack
    cpu->SP += 1; // pop
    status_reg = readmemory(cpu->SP + STACK_OFFSET);

    cpu->N = status_reg & (1 << 7);
    cpu->V = status_reg & (1 << 6);
    cpu->B = status_reg & (1 << 4);
    cpu->D = status_reg & (1 << 3);
    cpu->I = status_reg & (1 << 2);
    cpu->Z = status_reg & (1 << 1);
    cpu->C = status_reg & 1;

    // Retrieve program counter from stack
    cpu->SP += 1;
    lowbyte = readmemory(cpu->SP + STACK_OFFSET);
    cpu->SP += 1;
    highbyte = readmemory(cpu->SP + STACK_OFFSET);

    cpu->PC = lowbyte | (highbyte << 8);
}

// =------ execution + interrupts ------=
void reset(CPU *cpu) {
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    // Load addr at the reset vector into the PC
    lowbyte = readmemory(RESET_VEC_0);
    highbyte = readmemory(RESET_VEC_1);
    cpu->PC = lowbyte | (highbyte << 8);

    // Set flags to zero
    cpu->N = 0;
    cpu->V = 0;
    cpu->B = 0;
    cpu->D = 0;
    cpu->I = 0;
    cpu->Z = 0;
    cpu->C = 0;

    // Clear registers and helpers
    cpu->AC = 0;
    cpu->IX = 0;
    cpu->IY = 0;
    cpu->fetched = 0;
    cpu->rel_addr = 0;
    cpu->abs_addr = 0;
    cpu->halted = 0;
    cpu->halt_on_brk = 0;

    cpu->SP = STACK_RESET;

    // Note how this sets halt_on_brk to false. This is
    // the CPU's standard behavior.
}

void nmi(CPU *cpu) {
    uint8_t status_reg =  
        (cpu->N << 7) |
        (cpu->V << 6) | 
        (1 << 5)      | // Unused flag
        (0 << 4)      | // Set break to 0
        (cpu->D << 3) | 
        (cpu->I << 2) |
        (cpu->Z << 1) | 
        cpu->C;    
    uint16_t lowbyte = 0;
    uint16_t highbyte = 0;

    // Write program counter to stack
    writememory(cpu->SP + STACK_OFFSET, (cpu->PC >> 8) & 0x00FF);
    cpu->SP -= 1;
    writememory(cpu->SP + STACK_OFFSET, cpu->PC & 0x00FF);
    cpu->SP -= 1;

    // Write status register to stack
    writememory(cpu->SP + STACK_OFFSET, status_reg);
    cpu->SP -= 1;

    // Set I = 1 after status pushed onto stack
    cpu->I = 1;

    // Write from NMI vector to program counter
    cpu->abs_addr = NMI_VEC_0;
    lowbyte = readmemory(NMI_VEC_0);
    highbyte = readmemory(NMI_VEC_1);
    cpu->PC = lowbyte | (highbyte << 8);
}

void irq(CPU *cpu) {
    if (!cpu->I) {
        uint8_t status_reg =  
            (cpu->N << 7) |
            (cpu->V << 6) | 
            (1 << 5)      | // Unused flag
            (0 << 4)      | // Set break to 0
            (cpu->D << 3) | 
            (cpu->I << 2) |
            (cpu->Z << 1) | 
            cpu->C;    
        uint16_t lowbyte = 0;
        uint16_t highbyte = 0;

        // Write program counter to stack
        writememory(cpu->SP + STACK_OFFSET, (cpu->PC >> 8) & 0x00FF);
        cpu->SP -= 1;
        writememory(cpu->SP + STACK_OFFSET, cpu->PC & 0x00FF);
        cpu->SP -= 1;

        // Write status register to stack
        writememory(cpu->SP + STACK_OFFSET, status_reg);
        cpu->SP -= 1;

        // Set I = 1 after status pushed onto stack
        cpu->I = 1;

        // Write from NMI vector to program counter
        cpu->abs_addr = IRQ_VEC_0;
        lowbyte = readmemory(IRQ_VEC_0);
        highbyte = readmemory(IRQ_VEC_1);
        cpu->PC = lowbyte | (highbyte << 8);   
    }

    // It's essentially the same as nmi except it can only
    // go through when I is set
}

void execute_instruction(CPU *cpu) {
    cpu->opcode = readmemory(cpu->PC);  // get opcode at PC
    cpu->PC += 1;                       // increment PC by 1

    addrmode_table[cpu->opcode](cpu);   // select addressing mode
    ops_table[cpu->opcode](cpu);        // execute instruction
}

// =------ lookup tables ------=
// from: https://github.com/ivop/fake6502/

static void (*addrmode_table[256])(CPU*) = {
// 0    1   2    3   4   5   6   7   8    9   A    B    C    D    E    F
  imp,indx,imp,indx, zp, zp, zp, zp,imp, imm,acc, imm,abso,abso,abso,abso, // 0
  rel,indy,imp,indy,zpx,zpx,zpx,zpx,imp,absy,imp,absy,absx,absx,absx,absx, // 1
 abso,indx,imp,indx, zp, zp, zp, zp,imp, imm,acc, imm,abso,abso,abso,abso, // 2
  rel,indy,imp,indy,zpx,zpx,zpx,zpx,imp,absy,imp,absy,absx,absx,absx,absx, // 3
  imp,indx,imp,indx, zp, zp, zp, zp,imp, imm,acc, imm,abso,abso,abso,abso, // 4
  rel,indy,imp,indy,zpx,zpx,zpx,zpx,imp,absy,imp,absy,absx,absx,absx,absx, // 5
  imp,indx,imp,indx, zp, zp, zp, zp,imp, imm,acc, imm, ind,abso,abso,abso, // 6
  rel,indy,imp,indy,zpx,zpx,zpx,zpx,imp,absy,imp,absy,absx,absx,absx,absx, // 7
  imm,indx,imm,indx, zp, zp, zp, zp,imp, imm,imp, imm,abso,abso,abso,abso, // 8
  rel,indy,imp,indy,zpx,zpx,zpy,zpy,imp,absy,imp,absy,absx,absx,absy,absy, // 9
  imm,indx,imm,indx, zp, zp, zp, zp,imp, imm,imp, imm,abso,abso,abso,abso, // A
  rel,indy,imp,indy,zpx,zpx,zpy,zpy,imp,absy,imp,absy,absx,absx,absy,absy, // B
  imm,indx,imm,indx, zp, zp, zp, zp,imp, imm,imp, imm,abso,abso,abso,abso, // C
  rel,indy,imp,indy,zpx,zpx,zpx,zpx,imp,absy,imp,absy,absx,absx,absx,absx, // D
  imm,indx,imm,indx, zp, zp, zp, zp,imp, imm,imp, imm,abso,abso,abso,abso, // E
  rel,indy,imp,indy,zpx,zpx,zpx,zpx,imp,absy,imp,absy,absx,absx,absx,absx  // F
};

static void (*ops_table[256])(CPU*) = {
//   0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
    brk,ora,vvv,vvv,nop,ora,asl,vvv,php,ora,asl,vvv,nop,ora,asl,vvv, // 0
    bpl,ora,vvv,vvv,nop,ora,asl,vvv,clc,ora,nop,vvv,nop,ora,asl,vvv, // 1
    jsr,and,vvv,vvv,bit,and,rol,vvv,plp,and,rol,vvv,bit,and,rol,vvv, // 2
    bmi,and,vvv,vvv,nop,and,rol,vvv,sec,and,nop,vvv,nop,and,rol,vvv, // 3
    rti,eor,vvv,vvv,nop,eor,lsr,vvv,pha,eor,lsr,vvv,jmp,eor,lsr,vvv, // 4
    bvc,eor,vvv,vvv,nop,eor,lsr,vvv,cli,eor,nop,vvv,nop,eor,lsr,vvv, // 5
    rts,adc,vvv,vvv,nop,adc,ror,vvv,pla,adc,ror,vvv,jmp,adc,ror,vvv, // 6
    bvs,adc,vvv,vvv,nop,adc,ror,vvv,sei,adc,nop,vvv,nop,adc,ror,vvv, // 7
    nop,sta,nop,vvv,sty,sta,stx,vvv,dey,nop,txa,vvv,sty,sta,stx,vvv, // 8
    bcc,sta,vvv,vvv,sty,sta,stx,vvv,tya,sta,txs,vvv,vvv,sta,vvv,vvv, // 9
    ldy,lda,ldx,vvv,ldy,lda,ldx,vvv,tay,lda,tax,vvv,ldy,lda,ldx,vvv, // A
    bcs,lda,vvv,vvv,ldy,lda,ldx,vvv,clv,lda,tsx,vvv,ldy,lda,ldx,vvv, // B
    cpy,cmp,nop,vvv,cpy,cmp,dec,vvv,iny,cmp,dex,vvv,cpy,cmp,dec,vvv, // C
    bne,cmp,vvv,vvv,nop,cmp,dec,vvv,cld,cmp,nop,vvv,nop,cmp,dec,vvv, // D
    cpx,sbc,nop,vvv,cpx,sbc,inc,vvv,inx,sbc,nop,sbc,cpx,sbc,inc,vvv, // E
    beq,sbc,vvv,vvv,nop,sbc,inc,vvv,sed,sbc,nop,vvv,nop,sbc,inc,vvv  // F
};