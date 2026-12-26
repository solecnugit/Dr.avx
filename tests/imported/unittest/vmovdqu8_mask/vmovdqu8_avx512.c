#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// Declare the assembly functions
// vmovdqu8 stores 16 x 8-bit values using a 16-bit mask (XMM variant)
void vmovdqu8_func_xmm(uint8_t *source_array, uint8_t *dest_array, uint16_t mask_value);
// vmovdqu8 stores 32 x 8-bit values using a 32-bit mask (YMM variant)
void vmovdqu8_func_ymm(uint8_t *source_array, uint8_t *dest_array, uint32_t mask_value);
// Emulation function for 16 x 8-bit values using a 16-bit mask (XMM variant)
void vmovdqu8_emu_xmm(uint8_t *source_array, uint8_t *dest_array, uint16_t mask_value);
// Emulation function for 32 x 8-bit values using a 32-bit mask (YMM variant)
void vmovdqu8_emu(uint8_t *source_array, uint8_t *dest_array, uint32_t mask_value);

// C implementation of vmovdqu8 with mask (for reference)
void vmovdqu8_ref_xmm(uint8_t *source_array, uint8_t *dest_array, uint16_t mask_value) {
    // For each element in the destination vector (XMM - 16 elements)
    for (int i = 0; i < 16; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1U << i)) {
            // Perform the store operation: store source_array[i] to dest_array[i]
            dest_array[i] = source_array[i];
        }
        // If mask bit is 0, the destination remains unchanged (we don't zero it)
    }
}

void vmovdqu8_ref_ymm(uint8_t *source_array, uint8_t *dest_array, uint32_t mask_value) {
    // For each element in the destination vector (YMM - 32 elements)
    for (int i = 0; i < 32; i++) {
        // Check if this element is enabled by the mask
        if (mask_value & (1U << i)) {
            // Perform the store operation: store source_array[i] to dest_array[i]
            dest_array[i] = source_array[i];
        }
        // If mask bit is 0, the destination remains unchanged (we don't zero it)
    }
}

// Function to compare two arrays and report if they match
bool compare_results(uint8_t *expected, uint8_t *actual, int size, uint32_t mask) {
    bool match = true;
    int mismatches = 0;
    
    for (int i = 0; i < size; i++) {
        if (expected[i] != actual[i]) {
            if (mismatches == 0) {
                printf("\nMISMATCHES FOUND:\n");
            }
            printf("Element %2d: Expected: 0x%02X, Actual: 0x%02X - MISMATCH\n", 
                   i, expected[i], actual[i]);
            match = false;
            mismatches++;
        }
    }
    
    if (mismatches == 0) {
        printf("All elements match!\n");
    }
    
    return match;
}

// Function to run a single test with given data for XMM variant
bool run_test_xmm(uint8_t *source_data, uint16_t mask_value, int test_num) {
    uint8_t hw_dest_array[16];
    uint8_t ref_dest_array[16];
    uint8_t emu_dest_array[16];
    
    // Fill destination arrays with random values to ensure masked elements are preserved
    for (int i = 0; i < 16; i++) {
        uint8_t rand_val = rand() % UINT8_MAX;
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;  // Both arrays start with the same values
        emu_dest_array[i] = rand_val;  // Emulation array starts with the same values
    }
    
    printf("\n===== XMM TEST %d =====\n", test_num);
    printf("Using mask = 0x%04X (binary: ", mask_value);
    for (int i = 15; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
        if (i % 4 == 0 && i > 0) printf(" ");
    }
    printf(")\n\n");
    
    printf("Source array (elements to be copied):\n");
    for (int i = 0; i < 16; i++) {
        if (mask_value & (1U << i)) {
            printf("source_data[%2d] = 0x%02X (will be copied)\n", i, source_data[i]);
        }
    }
    printf("\n");
    
    // Call the assembly function (hardware implementation)
    vmovdqu8_func_xmm(source_data, hw_dest_array, mask_value);
    
    // Call the C reference implementation
    vmovdqu8_ref_xmm(source_data, ref_dest_array, mask_value);
    
    // Call the emulation implementation
    vmovdqu8_emu_xmm(source_data, emu_dest_array, mask_value);
    
    printf("Results (copied elements only):\n");
    for (int i = 0; i < 16; i++) {
            printf("Element %2d: HW=0x%02X, REF=0x%02X, EMU=0x%02X\n", 
                   i, hw_dest_array[i], ref_dest_array[i], emu_dest_array[i]);
    }
    
    // Compare results
    bool hw_vs_ref = compare_results(ref_dest_array, hw_dest_array, 16, 0xFFFF);
    printf("\nComparing EMU vs REF:\n");
    bool emu_vs_ref = compare_results(ref_dest_array, emu_dest_array, 16, 0xFFFF);
    
    bool test_passed = hw_vs_ref && emu_vs_ref;
    
    if (test_passed) {
        printf("\nXMM TEST %d PASSED! (HW, REF, and EMU all match)\n", test_num);
    } else {
        printf("\nXMM TEST %d FAILED: Results don't match!\n", test_num);
        if (!hw_vs_ref) printf("  - Hardware vs Reference: FAILED\n");
        if (!emu_vs_ref) printf("  - Emulation vs Reference: FAILED\n");
    }
    
    return test_passed;
}

// Function to run a single test with given data for YMM variant
bool run_test_ymm(uint8_t *source_data, uint32_t mask_value, int test_num) {
    uint8_t hw_dest_array[32];
    uint8_t ref_dest_array[32];
    uint8_t emu_dest_array[32];
    
    // Fill destination arrays with random values to ensure masked elements are preserved
    for (int i = 0; i < 32; i++) {
        uint8_t rand_val = rand() % UINT8_MAX;
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;  // Both arrays start with the same values
        emu_dest_array[i] = rand_val;  // Emulation array starts with the same values
    }
    
    printf("\n===== YMM TEST %d =====\n", test_num);
    printf("Using mask = 0x%08X (binary: ", mask_value);
    for (int i = 31; i >= 0; i--) {
        printf("%d", (mask_value >> i) & 1);
        if (i % 4 == 0 && i > 0) printf(" ");
    }
    printf(")\n\n");
    
    printf("Source array (elements to be copied):\n");
    for (int i = 0; i < 32; i++) {
        if (mask_value & (1U << i)) {
            printf("source_data[%2d] = 0x%02X (will be copied)\n", i, source_data[i]);
        }
    }
    printf("\n");
    
    // Call the assembly function (hardware implementation)
    vmovdqu8_func_ymm(source_data, hw_dest_array, mask_value);
    
    // Call the C reference implementation
    vmovdqu8_ref_ymm(source_data, ref_dest_array, mask_value);
    
    // Call the emulation implementation
    vmovdqu8_emu(source_data, emu_dest_array, mask_value);
    
    printf("Results:\n");
    for (int i = 0; i < 32; i++) {
            printf("Element %2d: HW=0x%02X, REF=0x%02X, EMU=0x%02X\n", 
                   i, hw_dest_array[i], ref_dest_array[i], emu_dest_array[i]);
    }
    
    // Compare results
    bool hw_vs_ref = compare_results(ref_dest_array, hw_dest_array, 32, 0xFFFFFFFF);
    printf("\nComparing EMU vs REF:\n");
    bool emu_vs_ref = compare_results(ref_dest_array, emu_dest_array, 32, 0xFFFFFFFF);
    
    bool test_passed = hw_vs_ref && emu_vs_ref;
    
    if (test_passed) {
        printf("\nYMM TEST %d PASSED! (HW, REF, and EMU all match)\n", test_num);
    } else {
        printf("\nYMM TEST %d FAILED: Results don't match!\n", test_num);
        if (!hw_vs_ref) printf("  - Hardware vs Reference: FAILED\n");
        if (!emu_vs_ref) printf("  - Emulation vs Reference: FAILED\n");
    }
    
    return test_passed;
}

// Generate random 8-bit value
uint8_t rand_uint8() {
    return rand() % UINT8_MAX;
}

int main() {
    // Seed random number generator
    srand(1);
    
    const int NUM_TESTS = 5;   // Number of tests to run per variant
    bool all_tests_passed = true;
    
    printf("Testing vmovdqu8 with XMM (128-bit) and YMM (256-bit) variants\n");
    printf("=================================================================\n");
    
    uint8_t source_data_xmm[16];
    for (int i = 0; i < 16; i++) {
        source_data_xmm[i] = rand_uint8();
    }

    uint8_t hw_dest_array[32];
    uint8_t ref_dest_array[32];
    uint8_t emu_dest_array[32];

    for (int i = 0; i < 32; i++) {
        uint8_t rand_val = rand() % UINT8_MAX;
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;  // Both arrays start with the same values
        emu_dest_array[i] = rand_val;  // Emulation array starts with the same values
    }

    
    // Elapsed times vary run to run; print them only on request.
    if (getenv("TEST_TIMING")) {
    // Precise timing measurement for vmovdqu8_func_xmm with 0xFFFF mask
    struct timespec start_time, end_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    for (int i = 0; i < 10000000; i++) {
        vmovdqu8_func_xmm(source_data_xmm, hw_dest_array, 0xFFFF);
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    
    // Calculate elapsed time in seconds and nanoseconds
    double elapsed_time = (end_time.tv_sec - start_time.tv_sec) + 
                         (end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    
    printf("vmovdqu8_func_xmm (mask=0xFFFF) - 10M iterations: %.6f seconds (%.3f ns per call)\n", 
           elapsed_time, elapsed_time * 1000000000.0 / 10000000.0);

    // Precise timing measurement for vmovdqu8_func_xmm with 0xA0A0 mask
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    for (int i = 0; i < 10000000; i++) {
        vmovdqu8_func_xmm(source_data_xmm, hw_dest_array, 0xA0A0);
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    
    elapsed_time = (end_time.tv_sec - start_time.tv_sec) + 
                   (end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    
    printf("vmovdqu8_func_xmm (mask=0xA0A0) - 10M iterations: %.6f seconds (%.3f ns per call)\n", 
           elapsed_time, elapsed_time * 1000000000.0 / 10000000.0);

    // Precise timing measurement for vmovdqu8_emu with 0xFFFF mask
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    for (int i = 0; i < 10000000; i++) {
        vmovdqu8_emu(source_data_xmm, hw_dest_array, 0xFFFF);
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    
    elapsed_time = (end_time.tv_sec - start_time.tv_sec) + 
                   (end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    
    printf("vmovdqu8_emu (mask=0xFFFF) - 10M iterations: %.6f seconds (%.3f ns per call)\n", 
           elapsed_time, elapsed_time * 1000000000.0 / 10000000.0);

    // Precise timing measurement for vmovdqu8_emu with 0xA0A0 mask
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    for (int i = 0; i < 10000000; i++) {
        vmovdqu8_emu(source_data_xmm, hw_dest_array, 0xA0A0);
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    
    elapsed_time = (end_time.tv_sec - start_time.tv_sec) + 
                   (end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    
    printf("vmovdqu8_emu (mask=0xA0A0) - 10M iterations: %.6f seconds (%.3f ns per call)\n", 
           elapsed_time, elapsed_time * 1000000000.0 / 10000000.0);
    }
    
    return all_tests_passed ? 0 : 1;  // Return 0 for success, 1 for failure
}

// Compilation commands:
// as -64 -o vmovdqu8_func.o vmovdqu8_func.s
// gcc -o vmovdqu8_test vmovdqu8_avx512.c vmovdqu8_func.o -mavx512f -mavx512bw -mavx512vl
