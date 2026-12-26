# Generic Makefile for AVX instruction test directories
CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -g -O0
TARGET = vprorq_avx512
ASM_SRC = vprorq_func.s
C_SRC = vprorq_avx512.c
ASM_OBJ = vprorq_func.o

# Mask test targets
MASK_TARGET = vprorq_mask_test
MASK_ASM_SRC = vprorq_merge_func.s
MASK_C_SRC = vprorq_mask_test.c
MASK_ASM_OBJ = vprorq_merge_func.o

# Instruction name (override when reusing this Makefile)
INSTRUCTION = template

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

# Generate new test files from hardcoded content
.PHONY: new
new:
ifndef INSTRUCTION
	$(error INSTRUCTION variable not set. Usage: make new INSTRUCTION=instname)
endif
	@echo "Creating new test files for $(INSTRUCTION)"
	@echo '#include <stdio.h>' > $(INSTRUCTION)_avx512.c
	@echo '#include <immintrin.h>' >> $(INSTRUCTION)_avx512.c
	@echo '#include <assert.h>\n' >> $(INSTRUCTION)_avx512.c
	@echo 'int kmovb_func(int mask_value);\n' >> $(INSTRUCTION)_avx512.c
	@echo 'int main() {' >> $(INSTRUCTION)_avx512.c
	@echo '    int k_value = 0x07f7;' >> $(INSTRUCTION)_avx512.c
	@echo '    int result_value = 0;' >> $(INSTRUCTION)_avx512.c
	@echo '    int expect_result = 0x0f7;' >> $(INSTRUCTION)_avx512.c
	@echo '    result_value = kmovb_func(k_value);' >> $(INSTRUCTION)_avx512.c
	@echo '    printf("Result: %d\\n", result_value);' >> $(INSTRUCTION)_avx512.c
	@echo '    printf("Expect result: %d\\n", expect_result);' >> $(INSTRUCTION)_avx512.c
	@echo '    assert(result_value == expect_result);' >> $(INSTRUCTION)_avx512.c
	@echo '    return 0;' >> $(INSTRUCTION)_avx512.c
	@echo '}' >> $(INSTRUCTION)_avx512.c

	@echo ".globl ${INSTRUCTION}_func" > ${INSTRUCTION}_func.s
	@echo ".type ${INSTRUCTION}_func, @function" >> ${INSTRUCTION}_func.s
	@echo "${INSTRUCTION}_func:" >> ${INSTRUCTION}_func.s
	@echo "    vmovdqu (%rdi), %ymm0" >> ${INSTRUCTION}_func.s
	@echo "    vmovdqu (%rsi), %ymm3" >> ${INSTRUCTION}_func.s
	@echo "    vmovdqu (%rdx), %ymm4" >> ${INSTRUCTION}_func.s
	@echo "    vpermt2w %ymm3, %ymm4, %ymm0" >> ${INSTRUCTION}_func.s
	@echo "    vmovdqu %ymm0, (%r8)" >> ${INSTRUCTION}_func.s
	@echo "    ret" >> ${INSTRUCTION}_func.s

	@echo "Created:"
	@echo "- $(INSTRUCTION)_avx512.c"
	@echo "- $(INSTRUCTION)_func.s"

.PHONY: all run clean
