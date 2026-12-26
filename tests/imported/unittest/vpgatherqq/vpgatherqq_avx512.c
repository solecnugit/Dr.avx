#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Declare the assembly function
// vpgatherqq gathers 4 x 64-bit values using 4 x 32-bit indices
void vpgatherqq_func(uint64_t *base_array, uint64_t *index_array, 
                    uint8_t mask_value, uint64_t *result_array);

// C emulation of vpgatherqq instruction
void vpgatherqq_emu(uint64_t *base_array, uint64_t *index_array, 
                   uint8_t mask_value, uint64_t *result_array) {
    // Start with result_array initialized to zeros (masked out parts remain zero)
    memset(result_array, 0, 4 * sizeof(uint64_t));
    
    // For each element in the destination vector
    for (int i = 0; i < 4; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1 << i)) {
            result_array[i] = base_array[index_array[i]];
        }
    }
}

int main() {
    // Seed random number generator
    srand(1);
    
    // Create a large base array for gathering from
    // We need enough space for various indices
    uint64_t base_array[32];
    
    // Fill with random values
    for (int i = 0; i < 32; i++) {
        // Generate random 64-bit values with some pattern to make them recognizable
        base_array[i] = ((uint64_t)rand() << 48) | 
                        ((uint64_t)rand() << 32) | 
                        ((uint64_t)rand() << 16) | 
                        (uint64_t)rand();
    }

    // Define indices for gathering (4 x 32-bit indices)
    // These will be random indices into base_array
    uint64_t index_array[4];
    
    // Generate random indices (restrict to 0-7 given the hardware limitation)
    for (int i = 0; i < 4; i++) {
        // Randomly decide if we should test with index > 7
        if (rand() % 4 == 0) {
            // Generate index beyond 7 (will test the hardware limitation)
            index_array[i] = 8 + (rand() % 24); // 8-31
        } else {
            // Generate index within 0-7
            index_array[i] = rand() % 8; // 0-7
        }
    }

    // Result array for gathered values
    uint64_t result_array[4];

    // Print test data
    printf("Base array (first 16 elements):\n");
    for (int i = 0; i < 16; i++) {
        printf("base_array[%2d] = 0x%016llX\n", i, base_array[i]);
    }
    printf("\n");

    printf("Index array: ");
    for (int i = 0; i < 4; i++) {
        printf("%llu ", index_array[i]);
    }
    printf("\n");
    printf("--------------------------------\n");

    // Test with full mask (all elements enabled)
    uint8_t mask_value = 0x0F; // Binary: 1111 (enable all 4 elements)

    printf("Testing with mask = 0x%02X (binary: ", mask_value);
    for (int i = 3; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");

    // Clear result array
    memset(result_array, 0, sizeof(result_array));

    // Call the assembly function
    vpgatherqq_func(base_array, index_array, mask_value, result_array);

    printf("Gathered results:\n");
    for (int i = 0; i < 4; i++) {
        printf("result_array[%d] = 0x%016llX", i, result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    printf("\n");

    // Test with partial mask
    mask_value = 0x05; // Binary: 0101 (enable elements 0 and 2)
    
    printf("Testing with mask = 0x%02X (binary: ", mask_value);
    for (int i = 3; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
    }
    printf(")\n\n");

    // Clear result array
    memset(result_array, 0, sizeof(result_array));

    // Call the assembly function again
    vpgatherqq_func(base_array, index_array, mask_value, result_array);

    printf("Gathered results with partial mask:\n");
    for (int i = 0; i < 4; i++) {
        printf("result_array[%d] = 0x%016llX", i, result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    
    // Test C emulation function
    printf("\n----- Testing C Emulation Function -----\n");
    
    // Test with full mask
    mask_value = 0x0F; // Binary: 1111 (enable all 4 elements)
    
    // Clear result array
    memset(result_array, 0, sizeof(result_array));
    
    // Call the C emulation function
    vpgatherqq_emu(base_array, index_array, mask_value, result_array);
    
    printf("\nC Emulation - Full mask (0x0F):\n");
    for (int i = 0; i < 4; i++) {
        printf("result_array[%d] = 0x%016llX", i, result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }
    
    // Test with partial mask
    mask_value = 0x05; // Binary: 0101 (enable elements 0 and 2)
    
    // Clear result array
    memset(result_array, 0, sizeof(result_array));
    
    // Call the C emulation function
    vpgatherqq_emu(base_array, index_array, mask_value, result_array);
    
    printf("\nC Emulation - Partial mask (0x05):\n");
    for (int i = 0; i < 4; i++) {
        printf("result_array[%d] = 0x%016llX", i, result_array[i]);
        if (mask_value & (1 << i)) {
            printf(" (from base_array[%d])", index_array[i]);
        } else {
            printf(" (masked - should be 0)");
        }
        printf("\n");
    }

    // Compare hardware and C emulation results
    printf("\n----- Comparing Hardware vs C Emulation -----\n");
    
    // Test cases with different masks
    uint8_t test_masks[] = {0x0F, 0x05, 0x0A, 0x03, 0x0C};
    int num_tests = sizeof(test_masks) / sizeof(test_masks[0]);
    int all_tests_passed = 1;
    
    for (int test = 0; test < num_tests; test++) {
        mask_value = test_masks[test];
        
        // Results from hardware implementation
        uint64_t hw_results[4] = {0};
        vpgatherqq_func(base_array, index_array, mask_value, hw_results);
        
        // Results from C emulation
        uint64_t emu_results[4] = {0};
        vpgatherqq_emu(base_array, index_array, mask_value, emu_results);
        
        // Compare results
        int test_passed = 1;
        for (int i = 0; i < 4; i++) {
            if (hw_results[i] != emu_results[i]) {
                test_passed = 0;
                all_tests_passed = 0;
                break;
            }
        }
        
        printf("Test with mask 0x%02X: %s\n", mask_value, 
               test_passed ? "PASSED ✓" : "FAILED ✗");
        
        if (!test_passed) {
            printf("  Differences found:\n");
            for (int i = 0; i < 4; i++) {
                if (hw_results[i] != emu_results[i]) {
                    printf("  Element[%d]: HW=0x%016llX, EMU=0x%016llX\n", 
                           i, hw_results[i], emu_results[i]);
                }
            }
        }
    }
    
    printf("\nOverall comparison: %s\n", 
           all_tests_passed ? "All tests PASSED ✓" : "Some tests FAILED ✗");

    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o vpgatherqq_func.o vpgatherqq_func.s
// gcc -o vpgatherqq_test vpgatherqq_avx512.c vpgatherqq_func.o -mavx512f -mavx512bw
