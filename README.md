# c-6502emu
A simple 6502 emulator implemented purely in C. Created as an educational project.

> Built for Linux and tested on Ubuntu 24.04.04 WSL2

## Overview
c-6502emu is a simple (*mostly) instruction-accurate 6502 emulator that lets you step through 6502 programs and visualize the CPU's state and memory contents. Only the official 56 instructions are implemented. The emulator continues execution until a BRK instruction is called. If a program has no BRK instruction, the emulator will execute indefinitely. 

In the programs folder, a sample program fib13.bin is provided. It computes the 13th fibonacci number and stores the result in the X register.

![thumbnail.png](images/thumbnail.png)

*The emulator does not support decimal mode arithmetic

## Building and Running
Requires `gcc` and `make`
### 1. Clone the repository
```bash
git clone <repository-url>
```
### 2. Build the project using the provided Makefile
```bash
make
```
### 3. Run the emulator. 
```bash
./bin/execution.out <program-to-execute>
```

### Assembling programs
This emulator loads programs at `0x8000` in memory. To ensure assemblers generate correct binaries, use the `ORG` directive with `$8000`.

## Project Structure

``` bash
├── Makefile
├── README.md
├── bin                 # compiled binaries
├── include
│   ├── cpu.h           
│   ├── execution.h
│   └── memory.h        
├── programs
│   ├── fib13.bin       # sample 6502 program
├── src
│   ├── cpu.c           # main 6502 logic
│   ├── execution.c     # emulator interface and exeuction
│   └── memory.c        # global memory interface
├── test
│   ├── functional.c    # functional test runner
│   ├── sst.c           # test setup
│   └── sst.h           # test header
```

## Verification

### Single step tests
Single step tests ran against [nes6502 single step tests](https://github.com/SingleStepTests/65x02). Non-official instructions were skipped. Running tests requires [cJSON](https://github.com/davegamble/cjson) and [65x02](https://github.com/SingleStepTests/65x02). Clone 65x02 with
```bash
git clone --depth 1 https://github.com/SingleStepTests/65x02
```
To build the tests
```bash
make bin/sst.out
```
Then run
```bash
./bin/sst.out
```
Results are output to `test/log/results.log`. 

### Functional test
Runs [Klaus Dormann's 6502 functional test](https://github.com/Klaus2m5/6502_65C02_functional_tests). 

```bash
git clone https://github.com/Klaus2m5/6502_65C02_functional_tests
cd 6502_65C02_functional_tests

# decimal mode is not supported, so disable those tests
sed -i 's/^disable_decimal = 0/disable_decimal = 1/' 6502_functional_test.a65

# assemble
python3 -I -m zipfile -e as65_142.zip as65_tool
chmod +x as65_tool/as65
./as65_tool/as65 -l -m -w -h0 6502_functional_test.a65
cd ..

# build and run
make bin/functional.out
./bin/functional.out
```

The test expects the success at `$336D`.

## Credits
[NES Emulator Part #2: The CPU (6502 Implementation)](https://youtu.be/8XmxKPJDGU0?si=rn4M7bn3G-WCOGdT) by javidx9
- Much of the addressing mode logic was referenced from this video

[fake6502](https://github.com/ivop/fake6502) by ivop
- Opcode lookup tables

[Stompy](https://www.alveussanctuary.org/ambassadors/stompy)
- Thumbnail model