#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Assembly function declaration - YMM mem2reg with mask  
extern void vmovdqa64_ymm_mem2reg_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask);

// C reference implementation
void vmovdqa64_ymm_mem2reg_mask_ref(uint64_t *src, uint64_t *dst, uint8_t mask) {
    // YMM register contains 4 x 64-bit elements
    for (int i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            dst[i] = src[i];
        }
        // If mask bit is 0, destination register element remains unchanged
    }
}

// Function to compare results
bool compare_results(uint64_t *expected, uint64_t *actual, int size, const char *test_name) {
    bool match = true;
    printf("\n%s Results:\n", test_name);
    for (int i = 0; i < size; i++) {
        bool element_match = (expected[i] == actual[i]);
        if (!element_match) match = false;
        printf("Element %d: Expected: 0x%016lX, Actual: 0x%016lX - %s\n", 
               i, expected[i], actual[i], element_match ? "Match" : "MISMATCH");
    }
    return match;
}

// Test function
bool run_test(uint64_t *src_data, uint8_t mask_value, int test_num) {
    uint64_t hw_dst[4], ref_dst[4];
    
    // Initialize destination register with random values
    for (int i = 0; i < 4; i++) {
        uint64_t rand_val = ((uint64_t)rand() << 32) | rand();
        hw_dst[i] = ref_dst[i] = rand_val;
    }
    
    printf("\n===== YMM MEM2REG MASK TEST %d =====\n", test_num);
    printf("Mask: 0x%02X (binary: %c%c%c%c)\n", mask_value, 
           (mask_value & 8) ? '1' : '0', (mask_value & 4) ? '1' : '0',
           (mask_value & 2) ? '1' : '0', (mask_value & 1) ? '1' : '0');
    
    printf("Source Memory: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           src_data[0], src_data[1], src_data[2], src_data[3]);
    printf("Initial Register: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           hw_dst[0], hw_dst[1], hw_dst[2], hw_dst[3]);
    
    // Call assembly and reference functions
    vmovdqa64_ymm_mem2reg_mask_func(src_data, hw_dst, mask_value);
    vmovdqa64_ymm_mem2reg_mask_ref(src_data, ref_dst, mask_value);
    
    printf("HW Result: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           hw_dst[0], hw_dst[1], hw_dst[2], hw_dst[3]);
    printf("REF Result: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           ref_dst[0], ref_dst[1], ref_dst[2], ref_dst[3]);
    
    bool test_passed = compare_results(ref_dst, hw_dst, 4, "YMM MEM2REG MASK");
    
    printf("\nTEST %d %s!\n", test_num, test_passed ? "PASSED" : "FAILED");
    return test_passed;
}

uint64_t rand_uint64() {
    return ((uint64_t)rand() << 32) | rand();
}

int main() {
    srand(1);
    
    const int NUM_TESTS = 10;
    bool all_tests_passed = true;
    
    // Test cases with different mask patterns
    uint8_t test_masks[] = {0xF, 0x0, 0x5, 0xA, 0x3, 0xC, 0x1, 0x8, 0x7, 0xE};
    
    for (int test = 0; test < NUM_TESTS; test++) {
        uint64_t src_data[4] __attribute__((aligned(32)));
        for (int i = 0; i < 4; i++) {
            src_data[i] = rand_uint64();
        }
        
        if (!run_test(src_data, test_masks[test], test + 1)) {
            all_tests_passed = false;
        }
    }
    
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d YMM MEM2REG MASK TESTS PASSED!\n", NUM_TESTS);
    } else {
        printf("YMM MEM2REG MASK TESTS FAILED!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}
