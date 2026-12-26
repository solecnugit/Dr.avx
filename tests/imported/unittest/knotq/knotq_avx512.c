#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// knotq performs bitwise NOT on a 64-bit mask register
void knotq_func(uint64_t input_mask, uint64_t *result);

// C reference implementation of knotq (bitwise NOT)
uint64_t knotq_ref(uint64_t input_mask) {
    return ~input_mask;
}

// Function to print binary representation of a 64-bit value
void print_binary64(uint64_t value) {
    for (int i = 63; i >= 0; i--) {
        printf("%d", (int)((value >> i) & 1));
        if (i % 4 == 0 && i != 0) printf(" ");
    }
}

// Function to run a single test with given data
bool run_test(uint64_t input_mask, int test_num) {
    uint64_t hw_result = 0;
    uint64_t ref_result;
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Input mask = 0x%016lX\n", input_mask);
    printf("Binary:      ");
    print_binary64(input_mask);
    printf("\n");
    
    // Call the assembly function (hardware implementation)
    knotq_func(input_mask, &hw_result);
    
    // Call the C reference implementation
    ref_result = knotq_ref(input_mask);
    
    printf("Hardware result (NOT): 0x%016lX\n", hw_result);
    printf("Binary:                ");
    print_binary64(hw_result);
    printf("\n");
    
    printf("Reference result (NOT): 0x%016lX\n", ref_result);
    printf("Binary:                 ");
    print_binary64(ref_result);
    printf("\n");
    
    bool test_passed = (hw_result == ref_result);
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
        printf("Expected: 0x%016lX, Got: 0x%016lX\n", ref_result, hw_result);
    }
    
    return test_passed;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_PREDEFINED_TESTS = 16;
    const int NUM_RANDOM_TESTS = 6;
    const int TOTAL_TESTS = NUM_PREDEFINED_TESTS + NUM_RANDOM_TESTS;
    bool all_tests_passed = true;
    
    // Predefined test cases covering various scenarios
    uint64_t test_masks[] = {
        0x0000000000000000ULL,  // All zeros -> All ones
        0xFFFFFFFFFFFFFFFFULL,  // All ones -> All zeros
        0x5555555555555555ULL,  // Alternating pattern 0101...
        0xAAAAAAAAAAAAAAAAULL,  // Alternating pattern 1010...
        0x00000000FFFFFFFFULL,  // Lower dword set
        0xFFFFFFFF00000000ULL,  // Upper dword set
        0x0F0F0F0F0F0F0F0FULL,  // Nibble pattern
        0xF0F0F0F0F0F0F0F0ULL,  // Inverse nibble pattern
        0x8000000000000001ULL,  // Edge bits
        0x7FFFFFFFFFFFFFFEULL,  // All but edge bits
        0x3333333333333333ULL,  // Pattern 00110011...
        0xCCCCCCCCCCCCCCCCULL,  // Pattern 11001100...
        0x123456789ABCDEF0ULL,  // Mixed pattern
        0x0FEDCBA987654321ULL,  // Inverse mixed pattern
        0xF0F0F0F00F0F0F0FULL,  // Complex pattern
        0x0F0F0F0FF0F0F0F0ULL   // Inverse complex pattern
    };
    
    // Run predefined tests
    printf("Running predefined test cases...\n");
    for (int test = 0; test < NUM_PREDEFINED_TESTS; test++) {
        if (!run_test(test_masks[test], test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Run random tests
    printf("\nRunning random test cases...\n");
    for (int test = 0; test < NUM_RANDOM_TESTS; test++) {
        uint64_t mask = ((uint64_t)rand() << 32) | rand();
        
        if (!run_test(mask, NUM_PREDEFINED_TESTS + test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", TOTAL_TESTS);
        printf("KNOTQ instruction working correctly!\n");
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o knotq_func.o knotq_func.s
// gcc -o knotq_avx512 knotq_avx512.c knotq_func.o -mavx512f
