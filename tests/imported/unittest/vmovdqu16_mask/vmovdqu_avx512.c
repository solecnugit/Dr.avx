#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// vmovdqu16 stores 16 x 16-bit values using a 16-bit mask
void vmovdqu16_func(uint16_t *source_array, uint16_t *dest_array, uint16_t mask_value);

// Declare the assembly emulation function
void vmovdqu16_emu(uint16_t *source_array, uint16_t *dest_array, uint16_t mask_value);

// C implementation of vmovdqu16 with mask (for reference)
void vmovdqu16_ref(uint16_t *source_array, uint16_t *dest_array, uint16_t mask_value) {
    // For each element in the destination vector
    for (int i = 0; i < 16; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1 << i)) {
            // Perform the store operation: store source_array[i] to dest_array[i]
            dest_array[i] = source_array[i];
        }
        // If mask bit is 0, the destination remains unchanged (we don't zero it)
    }
}

// Function to compare two arrays and report if they match
bool compare_results(uint16_t *expected, uint16_t *actual, int size, uint16_t mask) {
    bool match = true;
    
    printf("\nComparing results:\n");
    for (int i = 0; i < size; i++) {
        bool element_match = true;
        
        // Only compare elements that are enabled by the mask
        if (mask & (1 << i)) {
            if (expected[i] != actual[i]) {
                match = false;
                element_match = false;
            }
        }
        
        printf("Element %2d: Expected: 0x%04X, Actual: 0x%04X - %s\n", 
               i, expected[i], actual[i], 
               element_match ? "Match" : "MISMATCH");
    }
    
    return match;
}

// Function to run a single test with given data
bool run_test(uint16_t *source_data, uint16_t mask_value, int test_num) {
    uint16_t hw_dest_array[16];
    uint16_t ref_dest_array[16];
    
    // Fill destination arrays with random values to ensure masked elements are preserved
    for (int i = 0; i < 16; i++) {
        uint16_t rand_val = rand() % UINT16_MAX;
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;  // Both arrays start with the same values
    }
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Using mask = 0x%04X (binary: ", mask_value);
    for (int i = 15; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");
    
    printf("Source array:\n");
    for (int i = 0; i < 16; i++) {
        printf("source_data[%2d] = 0x%04X %s\n", 
               i, source_data[i], 
               (mask_value & (1 << i)) ? "(will be copied)" : "(masked - will not be copied)");
    }
    printf("\n");

    printf("Initial destination array values:\n");
    for (int i = 0; i < 16; i++) {
        printf("dest_array[%2d] = 0x%04X\n", i, hw_dest_array[i]);
    }
    printf("\n");
    
    // Call the assembly function (hardware implementation)
    vmovdqu16_func(source_data, hw_dest_array, mask_value);
    
    // Call the C reference implementation
    vmovdqu16_ref(source_data, ref_dest_array, mask_value);
    
    printf("Hardware results (after vmovdqu16):\n");
    for (int i = 0; i < 16; i++) {
        printf("hw_dest_array[%2d] = 0x%04X", i, hw_dest_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (copied from source_data[%2d])", i);
        } else {
            printf(" (masked - original value preserved)");
        }
        printf("\n");
    }
    printf("\n");
    
    printf("Reference results:\n");
    for (int i = 0; i < 16; i++) {
        printf("ref_dest_array[%2d] = 0x%04X", i, ref_dest_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (copied from source_data[%2d])", i);
        } else {
            printf(" (masked - original value preserved)");
        }
        printf("\n");
    }
    
    // Compare results
    bool test_passed = compare_results(ref_dest_array, hw_dest_array, 16, 0xFFFF); // Compare all elements
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
    }
    
    return test_passed;
}

// Generate random 16-bit value
uint16_t rand_uint16() {
    return rand() % UINT16_MAX;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_TESTS = 10;   // Number of tests to run
    bool all_tests_passed = true;
    
    // Run multiple tests with random data
    for (int test = 1; test <= NUM_TESTS; test++) {
        // Create random source data
        uint16_t source_data[16];
        for (int i = 0; i < 16; i++) {
            source_data[i] = rand_uint16();
        }
        
        // Generate mask value
        uint16_t mask_value;
        if (test == 1) {
            // First test uses full mask for baseline
            mask_value = 0xFFFF;
        } else if (test == 2) {
            // Second test uses empty mask as edge case
            mask_value = 0x0000;
        } else if (test == 3) {
            // Third test uses alternating bits
            mask_value = 0x5555;
        } else if (test == 4) {
            // Fourth test uses alternating bits (opposite pattern)
            mask_value = 0xAAAA;
        } else {
            // Other tests use random masks
            mask_value = rand() & 0xFFFF;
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

// Compilation commands:
// as -64 -o vmovdqu_func.o vmovdqu_func.s
// as -64 -o vmovdqu_emu.o vmovdqu_emu.s
// gcc -o vmovdqu16_test vmovdqu_avx512.c vmovdqu_func.o vmovdqu_emu.o -mavx512f -mavx512bw
