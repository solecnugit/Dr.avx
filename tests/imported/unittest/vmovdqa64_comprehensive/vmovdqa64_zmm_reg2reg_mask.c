#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Assembly function declaration - ZMM reg2reg with mask
extern void vmovdqa64_zmm_reg2reg_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask);

// C reference implementation
void vmovdqa64_zmm_reg2reg_mask_ref(uint64_t *src, uint64_t *dst, uint8_t mask) {
    // ZMM register contains 8 x 64-bit elements
    for (int i = 0; i < 8; i++) {
        if (mask & (1 << i)) {
            dst[i] = src[i];
        }
        // If mask bit is 0, destination remains unchanged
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
    uint64_t hw_dst[8], ref_dst[8];
    
    // Initialize destination with random values
    for (int i = 0; i < 8; i++) {
        uint64_t rand_val = ((uint64_t)rand() << 32) | rand();
        hw_dst[i] = ref_dst[i] = rand_val;
    }
    
    printf("\n===== ZMM REG2REG MASK TEST %d =====\n", test_num);
    printf("Mask: 0x%02X (binary: ", mask_value);
    for (int i = 7; i >= 0; i--) {
        printf("%c", (mask_value & (1 << i)) ? '1' : '0');
    }
    printf(")\n");
    
    printf("Source: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%016lX%s", src_data[i], (i < 7) ? ", " : "");
    }
    printf("\n");
    
    printf("Initial Dest: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%016lX%s", hw_dst[i], (i < 7) ? ", " : "");
    }
    printf("\n");
    
    // Call assembly and reference functions
    vmovdqa64_zmm_reg2reg_mask_func(src_data, hw_dst, mask_value);
    vmovdqa64_zmm_reg2reg_mask_ref(src_data, ref_dst, mask_value);
    
    printf("HW Result: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%016lX%s", hw_dst[i], (i < 7) ? ", " : "");
    }
    printf("\n");
    
    printf("REF Result: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%016lX%s", ref_dst[i], (i < 7) ? ", " : "");
    }
    printf("\n");
    
    bool test_passed = compare_results(ref_dst, hw_dst, 8, "ZMM REG2REG MASK");
    
    printf("\nTEST %d %s!\n", test_num, test_passed ? "PASSED" : "FAILED");
    return test_passed;
}

uint64_t rand_uint64() {
    return ((uint64_t)rand() << 32) | rand();
}

int main() {
    srand(1);
    
    const int NUM_TESTS = 12;
    bool all_tests_passed = true;
    
    // Test cases with different mask patterns
    uint8_t test_masks[] = {0xFF, 0x00, 0x55, 0xAA, 0x0F, 0xF0, 0x33, 0xCC, 0x81, 0x42, 0x24, 0x18};
    
    for (int test = 0; test < NUM_TESTS; test++) {
        uint64_t src_data[8];
        for (int i = 0; i < 8; i++) {
            src_data[i] = rand_uint64();
        }
        
        if (!run_test(src_data, test_masks[test], test + 1)) {
            all_tests_passed = false;
        }
    }
    
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d ZMM REG2REG MASK TESTS PASSED!\n", NUM_TESTS);
    } else {
        printf("ZMM REG2REG MASK TESTS FAILED!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}
