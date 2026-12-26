# vpermi2w Tests

This directory contains tests for the `vpermi2w` AVX-512 instruction and its emulation implementation.

## Files

- `vpermi2w_func.s` - Assembly implementation of the vpermi2w instruction using AVX-512
- `vpermi2w_emu.s` - Assembly emulation of the vpermi2w instruction (runs on non-AVX512 systems)
- `vpermi2w_test.c` - Test harness that compares hardware, emulation, and reference implementations
- `vpermi2w_avx512.c` - Another test harness with C implementation for comparison
- `Makefile` - Build automation for the tests

## Building

To build all tests:
```
make
```

## Running

Run the standard test (with fixed seed):
```
make test
```

Run test with random seed:
```
make test_random
```

Run the AVX512 test suite:
```
make run_avx512
```

## Cleaning

Remove all compiled files:
```
make clean
```

## About vpermi2w Instruction

The `vpermi2w` instruction permutes word elements from two source operands based on indices in the first operand. The instruction format is:

```
vpermi2w ymm1, ymm2, ymm3/m256
```

Where:
- ymm1 contains indices and is the destination register
- ymm2 is the first source data register
- ymm3/m256 is the second source data register or memory location

For each word element in the destination, the instruction selects a word from either source, based on the indices:
- If index bit 4 (0x10) is 0, the word comes from the first source
- If index bit 4 (0x10) is 1, the word comes from the second source
- The lower 4 bits of the index select which word position to use from the source 