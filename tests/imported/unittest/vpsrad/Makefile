# Generic Makefile for AVX instruction test directories
CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -g -O0
TARGET = vpsrad_avx512
ASM_SRC = vpsrad_func.s
C_SRC = vpsrad_avx512.c
ASM_OBJ = vpsrad_func.o

# Mask test targets
MASK_TARGET = vpsrad_mask_test
MASK_ASM_SRC = vpsrad_merge_func.s
MASK_C_SRC = vpsrad_mask_test.c
MASK_ASM_OBJ = vpsrad_merge_func.o

# Instruction name
INSTRUCTION = vpsrad

# Source files
ASM_SRCS = $(wildcard *.s)
C_SRCS = $(wildcard *.c)

# Targets
AVX512_TARGET = $(INSTRUCTION)_avx512

# ISA-specific flags
AVX2_FLAGS = -mavx2
AVX512_FLAGS = -mavx512f -mavx512bw

# Default target
all: $(TARGET) $(MASK_TARGET)

$(ASM_OBJ): $(ASM_SRC)
	$(AS) -o $(ASM_OBJ) $(ASM_SRC)

$(TARGET): $(C_SRC) $(ASM_OBJ)
	$(CC) -o $(TARGET) $(C_SRC) $(ASM_OBJ) $(CFLAGS)

$(MASK_ASM_OBJ): $(MASK_ASM_SRC)
	$(AS) -o $(MASK_ASM_OBJ) $(MASK_ASM_SRC)

$(MASK_TARGET): $(MASK_C_SRC) $(MASK_ASM_OBJ)
	$(CC) -o $(MASK_TARGET) $(MASK_C_SRC) $(MASK_ASM_OBJ) $(CFLAGS)

run: $(TARGET)
	./$(TARGET)

run-mask: $(MASK_TARGET)
	./$(MASK_TARGET)

clean:
	rm -f $(TARGET) $(ASM_OBJ) $(MASK_TARGET) $(MASK_ASM_OBJ)

# Pattern rule for assembly -> object files
%.o: %.s
	$(AS) $< -o $@

# Pattern rules for ISA targets
%_avx512: %_avx512.c $(ASM_SRCS:.s=.o) 
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $^ -o $@ $(LDFLAGS)

.PHONY: all run clean
