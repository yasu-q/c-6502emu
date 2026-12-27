# Compiler and flags
CC = gcc
CFLAGS = -pedantic-errors -Wall -fstack-protector-all -Werror

# paths
INCLUDE_DIR = include
SRC_DIR = src
UTIL_DIR = $(SRC_DIR)/util
BIN_DIR = bin
TEST_DIR = test

# include headers
INCLUDES = -I$(INCLUDE_DIR)

# all at some point
all: $(BIN_DIR) $(BIN_DIR)/execution.out

# check if bin exists
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# =---------- SRC ----------=

# cpu.o
$(BIN_DIR)/cpu.o: $(SRC_DIR)/cpu.c $(INCLUDE_DIR)/cpu.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $(SRC_DIR)/cpu.c -o $(BIN_DIR)/cpu.o

# memory.o
$(BIN_DIR)/memory.o: $(SRC_DIR)/memory.c $(INCLUDE_DIR)/memory.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $(SRC_DIR)/memory.c -o $(BIN_DIR)/memory.o

# execution.o
$(BIN_DIR)/execution.o: $(SRC_DIR)/execution.c $(INCLUDE_DIR)/cpu.h $(INCLUDE_DIR)/memory.h $(INCLUDE_DIR)/execution.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $(SRC_DIR)/execution.c -o $(BIN_DIR)/execution.o

# execution.out
$(BIN_DIR)/execution.out: $(BIN_DIR)/execution.o $(BIN_DIR)/cpu.o $(BIN_DIR)/memory.o
	$(CC) $(BIN_DIR)/execution.o $(BIN_DIR)/cpu.o $(BIN_DIR)/memory.o -o $(BIN_DIR)/execution.out

# =---------- TEST ----------=

# sst.o
$(BIN_DIR)/sst.o: $(TEST_DIR)/sst.c $(TEST_DIR)/sst.h $(INCLUDE_DIR)/cpu.h $(INCLUDE_DIR)/memory.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $(TEST_DIR)/sst.c -o $(BIN_DIR)/sst.o

# sst.out | -lcjson is the linker flag for cjson
$(BIN_DIR)/sst.out: $(BIN_DIR)/sst.o $(BIN_DIR)/cpu.o $(BIN_DIR)/memory.o
	$(CC) $(BIN_DIR)/sst.o $(BIN_DIR)/cpu.o $(BIN_DIR)/memory.o -o $(BIN_DIR)/sst.out -lcjson 

# functional.o
$(BIN_DIR)/functional.o: $(TEST_DIR)/functional.c $(INCLUDE_DIR)/cpu.h $(INCLUDE_DIR)/memory.h | $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $(TEST_DIR)/functional.c -o $(BIN_DIR)/functional.o

# functional.out
$(BIN_DIR)/functional.out: $(BIN_DIR)/functional.o $(BIN_DIR)/cpu.o $(BIN_DIR)/memory.o
	$(CC) $(BIN_DIR)/functional.o $(BIN_DIR)/cpu.o $(BIN_DIR)/memory.o -o $(BIN_DIR)/functional.out


# remove all .o and .out files in bin
clean:
	@rm -f $(BIN_DIR)/*.o $(BIN_DIR)/*.out $(BIN_DIR)/main