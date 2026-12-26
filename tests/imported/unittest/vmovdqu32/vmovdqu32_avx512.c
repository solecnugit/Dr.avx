#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// vmovdqu32 moves 8 x 32-bit values using an 8-bit mask
void vmovdqu32_func(uint32_t *source_array, uint32_t *dest_array, uint8_t mask_value);

// C implementation of vmovdqu32 with mask (for reference)
void vmovdqu32_ref(uint32_t *source_array, uint32_t *dest_array, uint8_t mask_value) {
    // For each element in the destination vector (8 x 32-bit elements in ymm)
    for (int i = 0; i < 8; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1 << i)) {
            // Perform the move operation: move source_array[i] to dest_array[i]
            dest_array[i] = source_array[i];
        }
        // If mask bit is 0, the destination remains unchanged (we don't zero it)
    }
}

// Function to compare two arrays and report if they match
bool compare_results(uint32_t *expected, uint32_t *actual, int size, uint8_t mask) {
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
        
        printf("Element %d: Expected: 0x%08X, Actual: 0x%08X - %s\n", 
               i, expected[i], actual[i], 
               element_match ? "Match" : "MISMATCH");
    }
    
    return match;
}

// Function to run a single test with given data
bool run_test(uint32_t *source_data, uint8_t mask_value, int test_num) {
    uint32_t hw_dest_array[8];
    uint32_t ref_dest_array[8];

    // Fill destination arrays with random values to ensure masked elements are preserved
    for (int i = 0; i < 8; i++) {
        uint32_t rand_val = rand();
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;  // Both arrays start with the same values
    }
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Using mask = 0x%02X (binary: ", mask_value);
    for (int i = 7; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");
    
    printf("Source array:\n");
    for (int i = 0; i < 8; i++) {
        printf("source_data[%d] = 0x%08X %s\n", 
               i, source_data[i], 
               (mask_value & (1 << i)) ? "(will be copied)" : "(masked - will not be copied)");
    }
    printf("\n");

    printf("Initial destination array values:\n");
    for (int i = 0; i < 8; i++) {
        printf("dest_array[%d] = 0x%08X\n", i, hw_dest_array[i]);
    }
    printf("\n");
    
    // Call the assembly function (hardware implementation)
    vmovdqu32_func(source_data, hw_dest_array, mask_value);
    
    // Call the C reference implementation
    vmovdqu32_ref(source_data, ref_dest_array, mask_value);
    
    printf("Hardware results (after vmovdqu32):\n");
    for (int i = 0; i < 8; i++) {
        printf("hw_dest_array[%d] = 0x%08X", i, hw_dest_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (copied from source_data[%d])", i);
        } else {
            printf(" (masked - original value preserved)");
        }
        printf("\n");
    }
    printf("\n");
    
    printf("Reference results:\n");
    for (int i = 0; i < 8; i++) {
        printf("ref_dest_array[%d] = 0x%08X", i, ref_dest_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (copied from source_data[%d])", i);
        } else {
            printf(" (masked - original value preserved)");
        }
        printf("\n");
    }
    
    // Compare results
    bool test_passed = compare_results(ref_dest_array, hw_dest_array, 8, 0xFF); // Compare all elements
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
    }
    
    return test_passed;
}

// Generate random 32-bit value
uint32_t rand_uint32() {
    return rand();
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_TESTS = 12;   // Number of tests to run
    bool all_tests_passed = true;
    
    // Run multiple tests with random data
    for (int test = 1; test <= NUM_TESTS; test++) {
        // Create random source data
        uint32_t source_data[8];
        for (int i = 0; i < 8; i++) {
            source_data[i] = rand_uint32();
        }
        
        // Generate mask value
        uint8_t mask_value;
        if (test == 1) {
            // First test uses full mask for baseline
            mask_value = 0xFF;
        } else if (test == 2) {
            // Second test uses empty mask as edge case
            mask_value = 0x00;
        } else if (test == 3) {
            // Third test uses alternating bits (low)
            mask_value = 0x55;
        } else if (test == 4) {
            // Fourth test uses alternating bits (high)
            mask_value = 0xAA;
        } else if (test == 5) {
            // Fifth test uses lower 4 bits only
            mask_value = 0x0F;
        } else if (test == 6) {
            // Sixth test uses upper 4 bits only
            mask_value = 0xF0;
        } else {
            // Other tests use random masks
            mask_value = rand() & 0xFF;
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
// as -64 -o vmovdqu32_func.o vmovdqu32_func.s
// gcc -o vmovdqu32_test vmovdqu32_avx512.c vmovdqu32_func.o -mavx512f
