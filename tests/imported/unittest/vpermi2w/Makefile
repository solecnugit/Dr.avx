CC = gcc
AS = as
CFLAGS = -Wall -O2 -mavx512f -mavx512bw
LDFLAGS = -mavx512f -mavx512bw

# Main targets
all: vpermi2w_test vpermi2w_avx512

# Test program
vpermi2w_test: vpermi2w_test.o vpermi2w_func.o vpermi2w_emu.o
	$(CC) $(LDFLAGS) -o $@ $^

# AVX512 implementation
vpermi2w_avx512: vpermi2w_avx512.o vpermi2w_func.o vpermi2w_emu.o
	$(CC) $(LDFLAGS) -o $@ $^

# Object files from C source
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Object files from assembly source
%.o: %.s
	$(AS) -o $@ $<

# Run the tests
test: vpermi2w_test
	./vpermi2w_test

# Run with random seed
test_random: vpermi2w_test
	./vpermi2w_test $(shell date +%s)

# Run the AVX512 implementation
run_avx512: vpermi2w_avx512
	./vpermi2w_avx512

# Clean up generated files
clean:
	rm -f *.o vpermi2w_test vpermi2w_avx512

.PHONY: all clean test test_random run_avx512 