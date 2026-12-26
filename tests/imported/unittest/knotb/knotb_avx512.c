#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// knotb performs bitwise NOT on an 8-bit mask register
void knotb_func(uint8_t input_mask, uint8_t *result);

// C reference implementation of knotb (bitwise NOT)
uint8_t knotb_ref(uint8_t input_mask) {
    return ~input_mask;
}

// Function to print binary representation of an 8-bit value
void print_binary8(uint8_t value) {
    for (int i = 7; i >= 0; i--) {
        printf("%d", (value >> i) & 1);
    }
}

// Function to run a single test with given data
bool run_test(uint8_t input_mask, int test_num) {
    uint8_t hw_result = 0;
    uint8_t ref_result;
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Input mask = 0x%02X (binary: ", input_mask);
    print_binary8(input_mask);
    printf(")\n");
    
    // Call the assembly function (hardware implementation)
    knotb_func(input_mask, &hw_result);
    
    // Call the C reference implementation
    ref_result = knotb_ref(input_mask);
    
    printf("Hardware result (NOT): 0x%02X (binary: ", hw_result);
    print_binary8(hw_result);
    printf(")\n");
    
    printf("Reference result (NOT): 0x%02X (binary: ", ref_result);
    print_binary8(ref_result);
    printf(")\n");
    
    bool test_passed = (hw_result == ref_result);
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
        printf("Expected: 0x%02X, Got: 0x%02X\n", ref_result, hw_result);
    }
    
    return test_passed;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_PREDEFINED_TESTS = 10;
    const int NUM_RANDOM_TESTS = 6;
    const int TOTAL_TESTS = NUM_PREDEFINED_TESTS + NUM_RANDOM_TESTS;
    bool all_tests_passed = true;
    
    // Predefined test cases covering various scenarios
    uint8_t test_masks[] = {
        0x00,  // All zeros -> All ones
        0xFF,  // All ones -> All zeros
        0x55,  // Alternating pattern 01010101
        0xAA,  // Alternating pattern 10101010
        0x0F,  // Lower nibble set
        0xF0,  // Upper nibble set
        0x33,  // Pattern 00110011
        0xCC,  // Pattern 11001100
        0x81,  // Edge bits
        0x7E   // All but edge bits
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
        uint8_t mask = rand() & 0xFF;
        
        if (!run_test(mask, NUM_PREDEFINED_TESTS + test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", TOTAL_TESTS);
        printf("KNOTB instruction working correctly!\n");
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o knotb_func.o knotb_func.s
// gcc -o knotb_avx512 knotb_avx512.c knotb_func.o -mavx512f -mavx512bw
