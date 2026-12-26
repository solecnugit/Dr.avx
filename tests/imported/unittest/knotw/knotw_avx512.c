#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// knotw performs bitwise NOT on a 16-bit mask register
void knotw_func(uint16_t input_mask, uint16_t *result);

// C reference implementation of knotw (bitwise NOT)
uint16_t knotw_ref(uint16_t input_mask) {
    return ~input_mask;
}

// Function to print binary representation of a 16-bit value
void print_binary16(uint16_t value) {
    for (int i = 15; i >= 0; i--) {
        printf("%d", (value >> i) & 1);
        if (i % 4 == 0 && i != 0) printf(" ");
    }
}

// Function to run a single test with given data
bool run_test(uint16_t input_mask, int test_num) {
    uint16_t hw_result = 0;
    uint16_t ref_result;
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Input mask = 0x%04X (binary: ", input_mask);
    print_binary16(input_mask);
    printf(")\n");
    
    // Call the assembly function (hardware implementation)
    knotw_func(input_mask, &hw_result);
    
    // Call the C reference implementation
    ref_result = knotw_ref(input_mask);
    
    printf("Hardware result (NOT): 0x%04X (binary: ", hw_result);
    print_binary16(hw_result);
    printf(")\n");
    
    printf("Reference result (NOT): 0x%04X (binary: ", ref_result);
    print_binary16(ref_result);
    printf(")\n");
    
    bool test_passed = (hw_result == ref_result);
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
        printf("Expected: 0x%04X, Got: 0x%04X\n", ref_result, hw_result);
    }
    
    return test_passed;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_PREDEFINED_TESTS = 12;
    const int NUM_RANDOM_TESTS = 6;
    const int TOTAL_TESTS = NUM_PREDEFINED_TESTS + NUM_RANDOM_TESTS;
    bool all_tests_passed = true;
    
    // Predefined test cases covering various scenarios
    uint16_t test_masks[] = {
        0x0000,  // All zeros -> All ones
        0xFFFF,  // All ones -> All zeros
        0x5555,  // Alternating pattern 0101...
        0xAAAA,  // Alternating pattern 1010...
        0x00FF,  // Lower byte set
        0xFF00,  // Upper byte set
        0x0F0F,  // Nibble pattern
        0xF0F0,  // Inverse nibble pattern
        0x8001,  // Edge bits
        0x7FFE,  // All but edge bits
        0x3C3C,  // Middle bits pattern
        0xC3C3   // Corner pattern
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
        uint16_t mask = rand() & 0xFFFF;
        
        if (!run_test(mask, NUM_PREDEFINED_TESTS + test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", TOTAL_TESTS);
        printf("KNOTW instruction working correctly!\n");
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o knotw_func.o knotw_func.s
// gcc -o knotw_avx512 knotw_avx512.c knotw_func.o -mavx512f
