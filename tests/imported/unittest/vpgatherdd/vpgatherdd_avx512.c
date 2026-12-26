#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// vpgatherdd gathers 8 x 32-bit values using 8 x 32-bit indices
void vpgatherdd_func(uint32_t *base_array, uint32_t *index_array, 
                    uint8_t mask_value, uint32_t *result_array);

// C emulation of vpgatherdd instruction
void vpgatherdd_emu(uint32_t *base_array, uint32_t *index_array, 
                   uint8_t mask_value, uint32_t *result_array) {
    // Start with result_array initialized to zeros (masked out parts remain zero)
    memset(result_array, 0, 8 * sizeof(uint32_t));
    
    // For each element in the destination vector
    for (int i = 0; i < 8; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1 << i)) {
            // Perform the gather operation: load from base_array[index_array[i]]
            result_array[i] = base_array[index_array[i]];
        }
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
bool run_test(uint32_t *base_array, uint32_t *index_array, uint8_t mask_value, int base_size, int test_num) {
    uint32_t hw_result_array[8];
    uint32_t emu_result_array[8];
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Using mask = 0x%02X (binary: ", mask_value);
    for (int i = 7; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");
    
    printf("Base array (selected elements):\n");
    for (int i = 0; i < 8; i++) {
        if (mask_value & (1 << i)) {
            int idx = index_array[i];
            printf("base_array[%2d] = 0x%08X\n", idx, base_array[idx]);
        }
    }
    printf("\n");

    printf("Index array: ");
    for (int i = 0; i < 8; i++) {
        printf("%d ", index_array[i]);
    }
    printf("\n");
    
    // Clear result arrays
    memset(hw_result_array, 0, sizeof(hw_result_array));
    memset(emu_result_array, 0, sizeof(emu_result_array));
    
    // Call the assembly function (hardware implementation)
    vpgatherdd_func(base_array, index_array, mask_value, hw_result_array);
    
    // Call the C emulation
    vpgatherdd_emu(base_array, index_array, mask_value, emu_result_array);
    
    printf("Hardware gathered results:\n");
    for (int i = 0; i < 8; i++) {
        printf("hw_result_array[%d] = 0x%08X", i, hw_result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    printf("\n");
    
    printf("Emulation gathered results:\n");
    for (int i = 0; i < 8; i++) {
        printf("emu_result_array[%d] = 0x%08X", i, emu_result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    
    // Compare results
    bool test_passed = compare_results(emu_result_array, hw_result_array, 8, mask_value);
    
    if (test_passed) {
        printf("\nTEST %d PASSED!\n", test_num);
    } else {
        printf("\nTEST %d FAILED: Results don't match!\n", test_num);
    }
    
    return test_passed;
}

// Generate random 32-bit value
uint32_t rand_uint32() {
    // Generate a random 32-bit integer
    return ((uint32_t)rand() << 16) | ((uint32_t)rand() & 0xFFFF);
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int BASE_SIZE = 256;  // Size of base array
    const int NUM_TESTS = 10;   // Number of tests to run
    bool all_tests_passed = true;
    
    // Create a large base array for gathering from
    uint32_t *base_array = (uint32_t *)malloc(BASE_SIZE * sizeof(uint32_t));
    if (!base_array) {
        printf("Memory allocation failed for base_array\n");
        return -1;
    }
    
    // Run multiple tests with random data
    for (int test = 1; test <= NUM_TESTS; test++) {
        // Fill base array with random values
        for (int i = 0; i < BASE_SIZE; i++) {
            base_array[i] = rand_uint32();
        }
        
        // Create random indices (within bounds of base_array)
        uint32_t index_array[8];
        for (int i = 0; i < 8; i++) {
            // Ensure indices are within bounds
            index_array[i] = rand() % BASE_SIZE;
        }
        
        // Generate random mask value
        uint8_t mask_value;
        if (test == 1) {
            // First test uses full mask for baseline
            mask_value = 0xFF;
        } else if (test == 2) {
            // Second test uses empty mask as edge case
            mask_value = 0x00;
        } else if (test == 3) {
            // Third test uses alternating bits
            mask_value = 0x55;
        } else {
            // Other tests use random masks
            mask_value = rand() & 0xFF;
        }
        
        // Run test with the generated data
        if (!run_test(base_array, index_array, mask_value, BASE_SIZE, test)) {
            all_tests_passed = false;
        }
    }
    
    // Free allocated memory
    free(base_array);
    
    // Final test result
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d TESTS PASSED: Hardware and emulation results match!\n", NUM_TESTS);
    } else {
        printf("TESTS FAILED: Hardware and emulation results don't match!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;  // Return 0 for success, 1 for failure
}

// Compilation commands:
// as -64 -o vpgatherdd_func.o vpgatherdd_func.s
// gcc -o vpgatherdd_test vpgatherdd_avx512.c vpgatherdd_func.o -mavx512f -mavx512bw