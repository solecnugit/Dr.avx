#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// kxnorb performs bitwise XNOR on two 8-bit mask registers
void kxnorb_func(uint8_t mask1, uint8_t mask2, uint8_t *result);

// C reference implementation of kxnorb (XNOR: ~(mask1 ^ mask2))
uint8_t kxnorb_ref(uint8_t mask1, uint8_t mask2) {
    return ~(mask1 ^ mask2);
}

// Function to print binary representation of an 8-bit value
void print_binary8(uint8_t value) {
    for (int i = 7; i >= 0; i--) {
        printf("%d", (value >> i) & 1);
    }
}

// Function to run a single test with given data
bool run_test(uint8_t mask1, uint8_t mask2, int test_num) {
    uint8_t hw_result = 0;
    uint8_t ref_result;
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("mask1 = 0x%02X (binary: ", mask1);
    print_binary8(mask1);
    printf(")\n");
    
    printf("mask2 = 0x%02X (binary: ", mask2);
    print_binary8(mask2);
    printf(")\n");
    
    printf("Expected XOR = 0x%02X (binary: ", mask1 ^ mask2);
    print_binary8(mask1 ^ mask2);
    printf(")\n\n");
    
    // Call the assembly function (hardware implementation)
    kxnorb_func(mask1, mask2, &hw_result);
    
    // Call the C reference implementation
    ref_result = kxnorb_ref(mask1, mask2);
    
    printf("Hardware result (XNOR): 0x%02X (binary: ", hw_result);
    print_binary8(hw_result);
    printf(")\n");
    
    printf("Reference result (XNOR): 0x%02X (binary: ", ref_result);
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
    
    const int NUM_PREDEFINED_TESTS = 12;
    const int NUM_RANDOM_TESTS = 8;
    const int TOTAL_TESTS = NUM_PREDEFINED_TESTS + NUM_RANDOM_TESTS;
    bool all_tests_passed = true;
    
    // Predefined test cases covering various scenarios
    uint8_t test_masks1[] = {
        0x00,  // All zeros
        0xFF,  // All ones  
        0x55,  // Alternating pattern 01010101
        0xAA,  // Alternating pattern 10101010
        0x0F,  // Lower nibble set
        0xF0,  // Upper nibble set
        0x33,  // Pattern 00110011
        0xCC,  // Pattern 11001100
        0x81,  // Edge bits
        0x7E,  // All but edge bits
        0x3C,  // Middle bits
        0xC3   // Corner pattern
    };
    
    uint8_t test_masks2[] = {
        0xFF,  // All ones
        0x00,  // All zeros
        0xAA,  // Inverse alternating
        0x55,  // Same alternating
        0xF0,  // Upper nibble
        0x0F,  // Lower nibble
        0xCC,  // Same pattern
        0x33,  // Inverse pattern
        0xFF,  // All ones
        0x81,  // Edge bits
        0x7E,  // All but edge bits
        0x3C   // Same middle bits
    };
    
    // Run predefined tests
    printf("Running predefined test cases...\n");
    for (int test = 0; test < NUM_PREDEFINED_TESTS; test++) {
        if (!run_test(test_masks1[test], test_masks2[test], test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Run random tests
    printf("\nRunning random test cases...\n");
    for (int test = 0; test < NUM_RANDOM_TESTS; test++) {
        uint8_t mask1 = rand() & 0xFF;
        uint8_t mask2 = rand() & 0xFF;
        
        if (!run_test(mask1, mask2, NUM_PREDEFINED_TESTS + test + 1)) {
            all_tests_passed = false;
        }
    }
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", TOTAL_TESTS);
        printf("KXNORB instruction working correctly!\n");
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o kxnorb.o kxnorb.s
// gcc -o kxnorb_avx512 kxnorb_avx512.c kxnorb.o -mavx512f -mavx512bw