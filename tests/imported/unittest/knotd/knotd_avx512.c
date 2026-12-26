#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// knotd performs bitwise NOT on a 32-bit mask register
void knotd_func(uint32_t input_mask, uint32_t *result);

// C reference implementation of knotd (bitwise NOT)
uint32_t knotd_ref(uint32_t input_mask) {
    return ~input_mask;
}

// Function to print binary representation of a 32-bit value
void print_binary32(uint32_t value) {
    for (int i = 31; i >= 0; i--) {
        printf("%d", (value >> i) & 1);
        if (i % 4 == 0 && i != 0) printf(" ");
    }
}

// Function to run a single test with given data
bool run_test(uint32_t input_mask, int test_num) {
    uint32_t hw_result = 0;
    uint32_t ref_result;
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Input mask = 0x%08X (binary: ", input_mask);
    print_binary32(input_mask);
    printf(")\n");
    
    // Call the assembly function (hardware implementation)
    knotd_func(input_mask, &hw_result);
    
    // Call the C reference implementation
    ref_result = knotd_ref(input_mask);
    
    printf("Hardware result (NOT): 0x%08X (binary: ", hw_result);
    print_binary32(hw_result);
    printf(")\n");
    
    printf("Reference result (NOT): 0x%08X (binary: ", ref_result);
    print_binary32(ref_result);
    printf(")\n");
    
    bool test_passed = (hw_result == ref_result);
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
        printf("Expected: 0x%08X, Got: 0x%08X\n", ref_result, hw_result);
    }
    
    return test_passed;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_PREDEFINED_TESTS = 14;
    const int NUM_RANDOM_TESTS = 6;
    const int TOTAL_TESTS = NUM_PREDEFINED_TESTS + NUM_RANDOM_TESTS;
    bool all_tests_passed = true;
    
    // Predefined test cases covering various scenarios
    uint32_t test_masks[] = {
        0x00000000,  // All zeros -> All ones
        0xFFFFFFFF,  // All ones -> All zeros
        0x55555555,  // Alternating pattern 0101...
        0xAAAAAAAA,  // Alternating pattern 1010...
        0x0000FFFF,  // Lower word set
        0xFFFF0000,  // Upper word set
        0x0F0F0F0F,  // Nibble pattern
        0xF0F0F0F0,  // Inverse nibble pattern
        0x80000001,  // Edge bits
        0x7FFFFFFE,  // All but edge bits
        0x33333333,  // Pattern 00110011...
        0xCCCCCCCC,  // Pattern 11001100...
        0x12345678,  // Mixed pattern
        0x87654321   // Inverse mixed pattern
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
        uint32_t mask = rand();
        
        if (!run_test(mask, NUM_PREDEFINED_TESTS + test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", TOTAL_TESTS);
        printf("KNOTD instruction working correctly!\n");
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o knotd_func.o knotd_func.s
// gcc -o knotd_avx512 knotd_avx512.c knotd_func.o -mavx512f
