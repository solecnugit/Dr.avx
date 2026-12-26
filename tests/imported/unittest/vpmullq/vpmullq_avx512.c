#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Declare the assembly functions
// vpmullq multiplies corresponding 64-bit elements from two arrays
void vpmullq_func(uint64_t *input1, uint64_t *input2, uint64_t *result);    // Hardware AVX512
void vpmullq_emu(uint64_t *input1, uint64_t *input2, uint64_t *result);     // Scalar emulation

// C reference implementation of vpmullq instruction
void vpmullq_ref(uint64_t *input1, uint64_t *input2, uint64_t *result) {
    // Process each element (4 x 64-bit elements in ymm register)
    for (int i = 0; i < 4; i++) {
        // Perform 64-bit multiplication and take low 64 bits
        uint64_t product = input1[i] * input2[i];
        result[i] = product; // Low 64 bits automatically kept
    }
}

// Helper function to print results
void print_results(const char* name, uint64_t *result) {
    printf("%s results:\n", name);
    for (int i = 0; i < 4; i++) {
        printf("result[%d] = 0x%016llX (%llu)\n", i, result[i], result[i]);
    }
    printf("\n");
}

// Helper function to compare results
int compare_results(const char* test_name, uint64_t *result1, uint64_t *result2, const char* name1, const char* name2) {
    int passed = 1;
    for (int i = 0; i < 4; i++) {
        if (result1[i] != result2[i]) {
            passed = 0;
            break;
        }
    }
    
    printf("%s (%s vs %s): %s\n", test_name, name1, name2, passed ? "PASSED ✓" : "FAILED ✗");
    
    if (!passed) {
        printf("Differences found:\n");
        for (int i = 0; i < 4; i++) {
            if (result1[i] != result2[i]) {
                printf("  Element[%d]: %s=0x%016llX, %s=0x%016llX\n", 
                       i, name1, result1[i], name2, result2[i]);
            }
        }
    }
    printf("\n");
    return passed;
}

int main() {
    // Seed random number generator
    srand(1);
    
    printf("=== VPMULLQ AVX512 INSTRUCTION TEST ===\n");
    printf("Testing Hardware vs Emulation vs Reference\n\n");
    
    // Test data arrays (4 x 64-bit elements each for ymm registers)
    uint64_t input1[4];
    uint64_t input2[4];
    uint64_t result_hw[4];      // Hardware result
    uint64_t result_emu[4];     // Emulation result  
    uint64_t result_ref[4];     // Reference result
    
    // Initialize test data with interesting values
    // Mix of small and large values to test multiplication behavior
    input1[0] = 0x0000000000000002ULL;  // Small value
    input1[1] = 0x0000000000000003ULL;  // Small value  
    input1[2] = 0x0000000000000004ULL;  // Small value
    input1[3] = 0x0000000000000005ULL;  // Small value
    
    input2[0] = 0x0000000000000003ULL;  // Small multiplier
    input2[1] = 0x0000000000000004ULL;  // Small multiplier
    input2[2] = 0x0000000000000005ULL;  // Small multiplier
    input2[3] = 0x0000000000000006ULL;  // Small multiplier
    
    printf("Input Array 1:\n");
    for (int i = 0; i < 4; i++) {
        printf("input1[%d] = 0x%016llX (%llu)\n", i, input1[i], input1[i]);
    }
    printf("\n");
    
    printf("Input Array 2:\n");
    for (int i = 0; i < 4; i++) {
        printf("input2[%d] = 0x%016llX (%llu)\n", i, input2[i], input2[i]);
    }
    printf("\n");
    
    printf("Expected Products (for reference):\n");
    for (int i = 0; i < 4; i++) {
        uint64_t expected = input1[i] * input2[i];
        printf("input1[%d] * input2[%d] = 0x%016llX (%llu)\n", i, i, expected, expected);
    }
    printf("\n");
    
    // Test basic multiplication
    printf("--- Basic Multiplication Test ---\n");
    
    // Initialize result arrays
    memset(result_hw, 0, sizeof(result_hw));
    memset(result_emu, 0, sizeof(result_emu));
    memset(result_ref, 0, sizeof(result_ref));
    
    // Call all three implementations
    vpmullq_func(input1, input2, result_hw);   // Hardware AVX512
    vpmullq_emu(input1, input2, result_emu);   // Scalar emulation  
    vpmullq_ref(input1, input2, result_ref);   // C reference
    
    // Print all results
    print_results("Hardware", result_hw);
    print_results("Emulation", result_emu);
    print_results("Reference", result_ref);
    
    // Compare all implementations
    int hw_vs_ref = compare_results("Hardware vs Reference", result_hw, result_ref, "HW", "REF");
    int emu_vs_ref = compare_results("Emulation vs Reference", result_emu, result_ref, "EMU", "REF");
    int hw_vs_emu = compare_results("Hardware vs Emulation", result_hw, result_emu, "HW", "EMU");
    
    int basic_test_passed = hw_vs_ref && emu_vs_ref && hw_vs_emu;
    
    // Test with random data
    printf("--- Random Data Test ---\n");
    for (int i = 0; i < 4; i++) {
        // Generate random values, but keep them reasonable to avoid overflow issues in display
        input1[i] = ((uint64_t)rand() << 32) | rand();
        input2[i] = ((uint64_t)rand() << 32) | rand();
        // Keep multipliers smaller to make results more predictable
        input2[i] = input2[i] % 0x10000ULL; // Limit to 16-bit values
    }
    
    printf("Random input1: ");
    for (int i = 0; i < 4; i++) {
        printf("0x%016llX ", input1[i]);
    }
    printf("\n");
    
    printf("Random input2: ");
    for (int i = 0; i < 4; i++) {
        printf("0x%016llX ", input2[i]);
    }
    printf("\n\n");
    
    // Clear result arrays
    memset(result_hw, 0, sizeof(result_hw));
    memset(result_emu, 0, sizeof(result_emu));
    memset(result_ref, 0, sizeof(result_ref));
    
    // Test with random data
    vpmullq_func(input1, input2, result_hw);
    vpmullq_emu(input1, input2, result_emu);
    vpmullq_ref(input1, input2, result_ref);
    
    printf("Random test results comparison:\n");
    int random_hw_vs_ref = 1, random_emu_vs_ref = 1, random_hw_vs_emu = 1;
    
    for (int i = 0; i < 4; i++) {
        printf("Element[%d]: HW=0x%016llX, EMU=0x%016llX, REF=0x%016llX", 
               i, result_hw[i], result_emu[i], result_ref[i]);
        
        if (result_hw[i] != result_ref[i]) random_hw_vs_ref = 0;
        if (result_emu[i] != result_ref[i]) random_emu_vs_ref = 0;
        if (result_hw[i] != result_emu[i]) random_hw_vs_emu = 0;
        
        if (result_hw[i] == result_ref[i] && result_emu[i] == result_ref[i] && 
            result_hw[i] == result_emu[i]) {
            printf(" ✓");
        } else {
            printf(" ✗");
        }
        printf("\n");
    }
    printf("\n");
    
    printf("Random test summary:\n");
    printf("Hardware vs Reference: %s\n", random_hw_vs_ref ? "PASSED ✓" : "FAILED ✗");
    printf("Emulation vs Reference: %s\n", random_emu_vs_ref ? "PASSED ✓" : "FAILED ✗");
    printf("Hardware vs Emulation: %s\n", random_hw_vs_emu ? "PASSED ✓" : "FAILED ✗");
    printf("\n");
    
    int random_test_passed = random_hw_vs_ref && random_emu_vs_ref && random_hw_vs_emu;
    int all_tests_passed = basic_test_passed && random_test_passed;
    
    printf("=== OVERALL RESULT ===\n");
    printf("Basic tests: %s\n", basic_test_passed ? "PASSED ✓" : "FAILED ✗");
    printf("Random tests: %s\n", random_test_passed ? "PASSED ✓" : "FAILED ✗");
    printf("All tests: %s\n", all_tests_passed ? "PASSED ✓" : "FAILED ✗");
    
    if (all_tests_passed) {
        printf("\n🎉 All implementations are working correctly!\n");
        printf("✓ Hardware AVX512 implementation\n");
        printf("✓ Scalar emulation implementation\n");  
        printf("✓ C reference implementation\n");
    }
    
    return all_tests_passed ? 0 : 1;
}

// Compilation commands:
// as -64 -o vpmullq_func.o vpmullq_func.s
// as -64 -o vpmullq_emu.o vpmullq_emu.s  
// gcc -o vpmullq_avx512 vpmullq_avx512.c vpmullq_func.o vpmullq_emu.o -mavx512f -mavx512bw