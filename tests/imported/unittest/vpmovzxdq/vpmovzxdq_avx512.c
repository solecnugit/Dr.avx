#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// vpmovzxdq zero-extends 32-bit integers to 64-bit integers using a mask
void vpmovzxdq_func(uint32_t *source_array, uint64_t *dest_array, uint8_t mask_value);
void vpmovzxdq_emu(uint32_t *source_array, uint64_t *dest_array, uint8_t mask_value);



// Function to run a single test with given data
bool run_test(uint32_t *source_data, uint8_t mask_value, int test_num) {
    uint64_t hw_dest_array[4];
    uint64_t ref_dest_array[4];
    
    // Fill destination arrays with random values to ensure masked elements are preserved
    for (int i = 0; i < 4; i++) {
        uint64_t rand_val = ((uint64_t)rand() << 32) | rand();
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;  // Both arrays start with the same values
    }
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Using mask = 0x%02X (binary: ", mask_value);
    for (int i = 3; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");
    
    printf("Source array (32-bit integers):\n");
    for (int i = 0; i < 4; i++) {
        printf("source_data[%d] = 0x%08X %s\n", 
               i, source_data[i], 
               (mask_value & (1 << i)) ? "(will be zero-extended)" : "(masked - will not be copied)");
    }
    printf("\n");

    printf("Initial destination array values (64-bit):\n");
    for (int i = 0; i < 4; i++) {
        printf("dest_array[%d] = 0x%016lX\n", i, hw_dest_array[i]);
    }
    printf("\n");
    
    // Compute reference using emulation, on the reference array copy
    vpmovzxdq_emu(source_data, ref_dest_array, mask_value);

    // Call the assembly function (hardware implementation)
    vpmovzxdq_func(source_data, hw_dest_array, mask_value);
    
    printf("Hardware results (after vpmovzxdq):\n");
    for (int i = 0; i < 4; i++) {
        printf("hw_dest_array[%d] = 0x%016lX", i, hw_dest_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (zero-extended from 0x%08X)", source_data[i]);
        } else {
            printf(" (masked - original value preserved)");
        }
        printf("\n");
    }
    printf("\n");
    
    // Compare with reference
    bool pass = true;
    for (int i = 0; i < 4; i++) {
        if (hw_dest_array[i] != ref_dest_array[i]) {
            pass = false;
        }
    }

    if (!pass) {
        printf("Reference results (emulation):\n");
        for (int i = 0; i < 4; i++) {
            printf("ref_dest_array[%d] = 0x%016lX\n", i, ref_dest_array[i]);
        }
        printf("\n");
    }

    return pass;
}

// Generate random 32-bit value
uint32_t rand_uint32() {
    return ((uint32_t)rand() << 16) | rand();
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_TESTS = 1;   // Number of tests to run
    bool all_tests_passed = true;
    
    // Run multiple tests with random data
    for (int test = 1; test <= NUM_TESTS; test++) {
        // Create random source data
        uint32_t source_data[4];
        for (int i = 0; i < 4; i++) {
            source_data[i] = rand_uint32();
        }
        
        // Generate mask value
        uint8_t mask_value;
        if (test == 1) {
            // First test uses full mask for baseline
            mask_value = 0x0F;  // 4-bit mask (all bits set)
        } else if (test == 2) {
            // Second test uses empty mask as edge case
            mask_value = 0x00;
        } else if (test == 3) {
            // Third test uses alternating bits
            mask_value = 0x05;  // 0101
        } else if (test == 4) {
            // Fourth test uses alternating bits (opposite pattern)
            mask_value = 0x0A;  // 1010
        } else {
            // Other tests use random masks
            mask_value = rand() & 0x0F;  // Random 4-bit mask
        }
        
        // Run test with the generated data
        if (!run_test(source_data, mask_value, test)) {
            all_tests_passed = false;
        }
    }
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", NUM_TESTS);
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;  // Return 0 for success, 1 for failure
}
