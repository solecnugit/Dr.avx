# Comprehensive vmovdqa64 test suite Makefile
CC = gcc
AS = as
CFLAGS = -O0 -g -Wall -Werror
AVX512_FLAGS = -mavx512f -mavx512bw

# Test targets
XMM_TESTS = vmovdqa64_xmm_reg2reg_mask vmovdqa64_xmm_reg2reg_nomask \
           vmovdqa64_xmm_reg2mem_mask vmovdqa64_xmm_mem2reg_mask

YMM_TESTS = vmovdqa64_ymm_reg2reg_mask vmovdqa64_ymm_reg2reg_nomask vmovdqa64_ymm_reg2mem_mask vmovdqa64_ymm_mem2reg_mask

ZMM_TESTS = vmovdqa64_zmm_reg2reg_mask

ALL_TESTS = $(XMM_TESTS) $(YMM_TESTS) $(ZMM_TESTS)

# Default target
all: $(ALL_TESTS)

# Pattern rule for assembly -> object files
%.o: %.s
	$(AS) $< -o $@

# Pattern rules for test targets
%: %.c %_func.o
	$(CC) $(CFLAGS) $(AVX512_FLAGS) $^ -o $@

# Individual test targets
vmovdqa64_xmm_reg2reg_mask: vmovdqa64_xmm_reg2reg_mask.c vmovdqa64_xmm_reg2reg_mask_func.o

vmovdqa64_xmm_reg2reg_nomask: vmovdqa64_xmm_reg2reg_nomask.c vmovdqa64_xmm_reg2reg_nomask_func.o

vmovdqa64_xmm_reg2mem_mask: vmovdqa64_xmm_reg2mem_mask.c vmovdqa64_xmm_reg2mem_mask_func.o

vmovdqa64_xmm_mem2reg_mask: vmovdqa64_xmm_mem2reg_mask.c vmovdqa64_xmm_mem2reg_mask_func.o

vmovdqa64_ymm_reg2reg_mask: vmovdqa64_ymm_reg2reg_mask.c vmovdqa64_ymm_reg2reg_mask_func.o

vmovdqa64_ymm_reg2reg_nomask: vmovdqa64_ymm_reg2reg_nomask.c vmovdqa64_ymm_reg2reg_nomask_func.o

vmovdqa64_ymm_reg2mem_mask: vmovdqa64_ymm_reg2mem_mask.c vmovdqa64_ymm_reg2mem_mask_func.o

vmovdqa64_ymm_mem2reg_mask: vmovdqa64_ymm_mem2reg_mask.c vmovdqa64_ymm_mem2reg_mask_func.o

vmovdqa64_zmm_reg2reg_mask: vmovdqa64_zmm_reg2reg_mask.c vmovdqa64_zmm_reg2reg_mask_func.o

# Test execution targets
.PHONY: test test-xmm test-ymm test-zmm clean

test: $(ALL_TESTS)
	@echo "Running comprehensive vmovdqa64 test suite..."
	@echo "=============================================="
	@for test in $(ALL_TESTS); do \
		echo "Running $$test..."; \
		./$$test || exit 1; \
		echo "$$test completed successfully."; \
		echo ""; \
	done
	@echo "=============================================="
	@echo "ALL TESTS PASSED!"

test-xmm: $(XMM_TESTS)
	@echo "Running XMM tests..."
	@for test in $(XMM_TESTS); do \
		echo "Running $$test..."; \
		./$$test || exit 1; \
		echo ""; \
	done
	@echo "XMM TESTS COMPLETED!"

test-ymm: $(YMM_TESTS)
	@echo "Running YMM tests..."
	@for test in $(YMM_TESTS); do \
		echo "Running $$test..."; \
		./$$test || exit 1; \
		echo ""; \
	done
	@echo "YMM TESTS COMPLETED!"

test-zmm: $(ZMM_TESTS)
	@echo "Running ZMM tests..."
	@for test in $(ZMM_TESTS); do \
		echo "Running $$test..."; \
		./$$test || exit 1; \
		echo ""; \
	done
	@echo "ZMM TESTS COMPLETED!"

clean:
	rm -f *.o $(ALL_TESTS)

# Help target
help:
	@echo "Available targets:"
	@echo "  all      - Build all test executables"
	@echo "  test     - Build and run all tests"
	@echo "  test-xmm - Build and run XMM tests only"
	@echo "  test-ymm - Build and run YMM tests only"
	@echo "  test-zmm - Build and run ZMM tests only"
	@echo "  clean    - Remove all object files and executables"
	@echo ""
	@echo "Individual test targets:"
	@for test in $(ALL_TESTS); do \
		echo "  $$test"; \
	done
