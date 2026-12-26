#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Assembly function declaration - YMM reg2reg without mask
extern void vmovdqa64_ymm_reg2reg_nomask_func(uint64_t *src, uint64_t *dst);

// C reference implementation
void vmovdqa64_ymm_reg2reg_nomask_ref(uint64_t *src, uint64_t *dst) {
    // YMM register contains 4 x 64-bit elements - copy all
    for (int i = 0; i < 4; i++) {
        dst[i] = src[i];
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
bool run_test(uint64_t *src_data, int test_num) {
    uint64_t hw_dst[4], ref_dst[4];
    
    // Initialize destination with random values
    for (int i = 0; i < 4; i++) {
        uint64_t rand_val = ((uint64_t)rand() << 32) | rand();
        hw_dst[i] = ref_dst[i] = rand_val;
    }
    
    printf("\n===== YMM REG2REG NO-MASK TEST %d =====\n", test_num);
    printf("Source: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           src_data[0], src_data[1], src_data[2], src_data[3]);
    printf("Initial Dest: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           hw_dst[0], hw_dst[1], hw_dst[2], hw_dst[3]);
    
    // Call assembly and reference functions
    vmovdqa64_ymm_reg2reg_nomask_func(src_data, hw_dst);
    vmovdqa64_ymm_reg2reg_nomask_ref(src_data, ref_dst);
    
    printf("HW Result: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           hw_dst[0], hw_dst[1], hw_dst[2], hw_dst[3]);
    printf("REF Result: [0x%016lX, 0x%016lX, 0x%016lX, 0x%016lX]\n", 
           ref_dst[0], ref_dst[1], ref_dst[2], ref_dst[3]);
    
    bool test_passed = compare_results(ref_dst, hw_dst, 4, "YMM REG2REG NO-MASK");
    
    printf("\nTEST %d %s!\n", test_num, test_passed ? "PASSED" : "FAILED");
    return test_passed;
}

uint64_t rand_uint64() {
    return ((uint64_t)rand() << 32) | rand();
}

int main() {
    srand(1);
    
    const int NUM_TESTS = 8;
    bool all_tests_passed = true;
    
    for (int test = 0; test < NUM_TESTS; test++) {
        uint64_t src_data[4];
        for (int i = 0; i < 4; i++) {
            src_data[i] = rand_uint64();
        }
        
        if (!run_test(src_data, test + 1)) {
            all_tests_passed = false;
        }
    }
    
    printf("\n================================\n");
    if (all_tests_passed) {
        printf("ALL %d YMM REG2REG NO-MASK TESTS PASSED!\n", NUM_TESTS);
    } else {
        printf("YMM REG2REG NO-MASK TESTS FAILED!\n");
    }
    printf("================================\n");
    
    return all_tests_passed ? 0 : 1;
}
