# Generic Makefile for AVX instruction tests
CC = gcc
AS = as
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw
LDFLAGS = 

# Instruction name (override when reusing this Makefile)
INSTRUCTION ?= vpermt2w
TEMPLATE_DIR = ../template

# Targets
AVX_TARGETS = $(INSTRUCTION)_avx2 $(INSTRUCTION)_avx512 
INTRINSIC_TARGET = $(INSTRUCTION)_intrinsic

# Source patterns
AVX2_SRC = $(INSTRUCTION)_avx2.c
AVX512_SRC = $(INSTRUCTION)_avx512.c
ASM_SRC = $(INSTRUCTION).s
INTRINSIC_SRC = $(INSTRUCTION)_instrinsic.c

# Compiler flags
AVX2_FLAGS = -mavx2
AVX512_FLAGS = -mavx512f -mavx512bw

.PHONY: all clean new run_mem run_test

all: $(AVX_TARGETS) $(INTRINSIC_TARGET) vpermt2w_test vpermt2w_mem

# Pattern rules for AVX targets
%_avx2: %.c
	$(CC) $(CFLAGS) $(AVX2_FLAGS) $< -o $@ $(LDFLAGS)

%_avx512: %_avx512.c %.o
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $^ -o $@ $(LDFLAGS)

%_intrinsic: %_instrinsic.c
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $< -o $@ $(LDFLAGS)

%.o: %.s
	$(AS) $< -o $@

# Specific rules for our new test
vpermt2w_avx512: vpermt2w_avx512.c vpermt2w_func.o
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $^ -o $@ $(LDFLAGS)

vpermt2w_test: vpermt2w_avx512.c vpermt2w_test.o
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $^ -o $@ $(LDFLAGS)

vpermt2w_mem: vpermt2w_mem.c vpermt2w_mem.o
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $^ -o $@ $(LDFLAGS)

vpermt2w_test.o: vpermt2w_test.s
	$(AS) $< -o $@

vpermt2w_mem.o: vpermt2w_mem.s
	$(AS) $< -o $@

# Generate new test from templates
new:
	@echo "Creating new test files for $(INSTRUCTION)"
	cp $(TEMPLATE_DIR)/xxx_avx512.c $(AVX512_SRC)
	cp $(TEMPLATE_DIR)/xxx_func.s $(ASM_SRC)
	cp $(TEMPLATE_DIR)/xxx_avx2.c $(AVX2_SRC)
	cp $(TEMPLATE_DIR)/xxx_instrinsic.c $(INTRINSIC_SRC)
	sed -i 's/xxx/$(INSTRUCTION)/g' *.c *.s

clean:
	rm -f *.o $(AVX_TARGETS) $(INTRINSIC_TARGET) vpermt2w_test vpermt2w_mem

run_mem: vpermt2w_mem
	./vpermt2w_mem

run_test: vpermt2w_test
	./vpermt2w_test
