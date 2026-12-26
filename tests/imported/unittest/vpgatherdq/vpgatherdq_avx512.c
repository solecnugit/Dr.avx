#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly function
// vpgatherdq gathers 4 x 64-bit values using 4 x 32-bit indices
void vpgatherdq_func(uint32_t *base_array, uint32_t *index_array, 
                    uint8_t mask_value, uint64_t *result_array);

// C emulation of vpgatherdq instruction
void vpgatherdq_emu(uint32_t *base_array, uint32_t *index_array, 
                   uint8_t mask_value, uint64_t *result_array) {
    // Start with result_array initialized to zeros (masked out parts remain zero)
    memset(result_array, 0, 4 * sizeof(uint64_t));
    
    // For each element in the destination vector 
    for (int i = 0; i < 4; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1 << i)) {
            // Use the correct scale factor (8 bytes instead of 4)
            uint32_t idx = index_array[i];
            result_array[i] = *((uint64_t*)((char*)base_array + idx * 8));
        }
    }
}

// Function to compare two arrays and report if they match
bool compare_results(uint64_t *expected, uint64_t *actual, int size, uint8_t mask) {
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
        
        printf("Element %d: Expected: 0x%016lX, Actual: 0x%016lX - %s\n", 
               i, expected[i], actual[i], 
               element_match ? "Match" : "MISMATCH");
    }
    
    return match;
}

// Function to run a single test with given data
bool run_test(uint32_t *base_array, uint32_t *index_array, uint8_t mask_value, int base_size, int test_num) {
    uint64_t hw_result_array[4];
    uint64_t emu_result_array[4];
    
    printf("\n===== TEST %d =====\n", test_num);
    printf("Using mask = 0x%02X (binary: ", mask_value);
    for (int i = 3; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");
    
    printf("Base array (selected elements):\n");
    for (int i = 0; i < 4; i++) {
        if (mask_value & (1 << i)) {
            int idx = index_array[i];
            printf("base_array[%2d] = 0x%016lX\n", idx, *((uint64_t*)(base_array + idx)));
        }
    }
    printf("\n");

    printf("Index array: ");
    for (int i = 0; i < 4; i++) {
        printf("%d ", index_array[i]);
    }
    printf("\n");
    
    // Clear result arrays
    memset(hw_result_array, 0, sizeof(hw_result_array));
    memset(emu_result_array, 0, sizeof(emu_result_array));
    
    // Call the assembly function (hardware implementation)
    vpgatherdq_func(base_array, index_array, mask_value, hw_result_array);
    
    // Call the C emulation
    vpgatherdq_emu(base_array, index_array, mask_value, emu_result_array);
    
    printf("Hardware gathered results:\n");
    for (int i = 0; i < 4; i++) {
        printf("hw_result_array[%d] = 0x%016lX", i, hw_result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    printf("\n");
    
    printf("Emulation gathered results:\n");
    for (int i = 0; i < 4; i++) {
        printf("emu_result_array[%d] = 0x%016lX", i, emu_result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    
    // Compare results
    bool test_passed = compare_results(emu_result_array, hw_result_array, 4, mask_value);
    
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

// Create aligned base array with 64-bit values
uint32_t* create_aligned_base_array(int size) {
    // Ensure base_array is aligned to 8-bytes for proper 64-bit access
    uint32_t *base_array = aligned_alloc(8, size * sizeof(uint32_t));
    if (!base_array) {
        printf("Memory allocation failed for base_array\n");
        exit(-1);
    }
    
    // Fill with random data
    for (int i = 0; i < size; i++) {
        base_array[i] = rand_uint32();
    }
    
    return base_array;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int BASE_SIZE = 256;  // Size of base array (in uint32_t units)
    const int NUM_TESTS = 10;   // Number of tests to run
    bool all_tests_passed = true;
    
    // Create a large base array for gathering from
    uint32_t *base_array = create_aligned_base_array(BASE_SIZE);
    
    // Run multiple tests with random data
    for (int test = 1; test <= NUM_TESTS; test++) {
        // Fill base array with random values
        for (int i = 0; i < BASE_SIZE; i++) {
            base_array[i] = rand_uint32();
        }
        
        // Create random indices (within bounds of base_array)
        uint32_t index_array[4];
        for (int i = 0; i < 4; i++) {
            // Ensure indices are within bounds and properly aligned for 64-bit access
            // We subtract 1 to ensure we can always access 2 consecutive 32-bit values safely
            index_array[i] = (rand() % (BASE_SIZE - 1)) & ~0x1;
        }
        
        // Generate random mask value
        uint8_t mask_value;
        if (test == 1) {
            // First test uses full mask for baseline
            mask_value = 0x0F;  // Only lower 4 bits are used
        } else if (test == 2) {
            // Second test uses empty mask as edge case
            mask_value = 0x00;
        } else if (test == 3) {
            // Third test uses alternating bits
            mask_value = 0x05;  // 0101 in binary
        } else {
            // Other tests use random masks (only use lower 4 bits)
            mask_value = rand() & 0x0F;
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
// as -64 -o vpgatherdq_func.o vpgatherdq_func.s
// gcc -o vpgatherdq_test vpgatherdq_avx512.c vpgatherdq_func.o -mavx512f -mavx512bw
