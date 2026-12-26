#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Declare the assembly functions
// vpandq performs bitwise AND on corresponding 64-bit elements from two arrays
void vpandq_func(uint64_t *input1, uint64_t *input2, uint64_t *result);    // Hardware AVX512
void vpandq_emu(uint64_t *input1, uint64_t *input2, uint64_t *result);     // Scalar emulation

// C reference implementation of vpandq instruction
static void vpandq_ref(uint64_t *input1, uint64_t *input2, uint64_t *result) {
    for (int i = 0; i < 4; i++) {
        result[i] = input1[i] & input2[i];
    }
}

// Helper function to print results
static void print_results(const char* name, uint64_t *result) {
    printf("%s results:\n", name);
    for (int i = 0; i < 4; i++) {
        printf("result[%d] = 0x%016llX (%llu)\n", i, result[i], result[i]);
    }
    printf("\n");
}

// Helper function to compare results
static int compare_results(const char* test_name, uint64_t *result1, uint64_t *result2,
                           const char* name1, const char* name2) {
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
    srand(1);

    printf("=== VPANDQ AVX512 INSTRUCTION TEST ===\n");
    printf("Testing Hardware vs Emulation vs Reference\n\n");

    uint64_t input1[4];
    uint64_t input2[4];
    uint64_t result_hw[4];
    uint64_t result_emu[4];
    uint64_t result_ref[4];

    // Initialize deterministic test vectors
    input1[0] = 0xFFFFFFFF00000000ULL;
    input1[1] = 0x123456789ABCDEF0ULL;
    input1[2] = 0x0F0F0F0F0F0F0F0FULL;
    input1[3] = 0xAAAAAAAA55555555ULL;

    input2[0] = 0x00000000FFFFFFFFULL;
    input2[1] = 0x0F0F0F0F0F0F0F0FULL;
    input2[2] = 0xFFFFFFFFFFFFFFFFULL;
    input2[3] = 0x33333333CCCCCCCCULL;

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

    printf("Expected AND Results (for reference):\n");
    for (int i = 0; i < 4; i++) {
        uint64_t expected = input1[i] & input2[i];
        printf("input1[%d] & input2[%d] = 0x%016llX (%llu)\n", i, i, expected, expected);
    }
    printf("\n");

    printf("--- Basic AND Test ---\n");

    memset(result_hw, 0, sizeof(result_hw));
    memset(result_emu, 0, sizeof(result_emu));
    memset(result_ref, 0, sizeof(result_ref));

    vpandq_func(input1, input2, result_hw);
    vpandq_emu(input1, input2, result_emu);
    vpandq_ref(input1, input2, result_ref);

    // Elapsed times vary run to run; print them only on request.
    if (getenv("TEST_TIMING")) {
    struct timespec start_time, end_time;
    double elapsed_time;

    clock_gettime(CLOCK_MONOTONIC, &start_time);
    for (int i = 0; i < 10000000; i++) {
        vpandq_func(input1, input2, result_hw);
    }

    clock_gettime(CLOCK_MONOTONIC, &end_time);
    elapsed_time = (end_time.tv_sec - start_time.tv_sec) +
                   (end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    printf("vpandq_func: %.6f seconds (%.3f ns per call)\n", elapsed_time, elapsed_time * 1000000000.0 / 10000000.0);

    clock_gettime(CLOCK_MONOTONIC, &start_time);
    for (int i = 0; i < 10000000; i++) {
        vpandq_emu(input1, input2, result_emu);
    }

    clock_gettime(CLOCK_MONOTONIC, &end_time);

    elapsed_time = (end_time.tv_sec - start_time.tv_sec) +
                   (end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;
    printf("vpandq_emu: %.6f seconds (%.3f ns per call)\n", elapsed_time, elapsed_time * 1000000000.0 / 10000000.0);
    }


    print_results("Hardware", result_hw);
    print_results("Emulation", result_emu);
    print_results("Reference", result_ref);

    int hw_vs_ref = compare_results("Hardware vs Reference", result_hw, result_ref, "HW", "REF");
    int emu_vs_ref = compare_results("Emulation vs Reference", result_emu, result_ref, "EMU", "REF");
    int hw_vs_emu = compare_results("Hardware vs Emulation", result_hw, result_emu, "HW", "EMU");

    int basic_test_passed = hw_vs_ref && emu_vs_ref && hw_vs_emu;

    // Random data test
    printf("--- Random Data Test ---\n");
    for (int i = 0; i < 4; i++) {
        input1[i] = ((uint64_t)rand() << 32) | rand();
        input2[i] = ((uint64_t)rand() << 32) | rand();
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

    memset(result_hw, 0, sizeof(result_hw));
    memset(result_emu, 0, sizeof(result_emu));
    memset(result_ref, 0, sizeof(result_ref));

    vpandq_func(input1, input2, result_hw);
    vpandq_emu(input1, input2, result_emu);
    vpandq_ref(input1, input2, result_ref);

    printf("Random test results comparison:\n");
    int random_hw_vs_ref = 1, random_emu_vs_ref = 1, random_hw_vs_emu = 1;
    for (int i = 0; i < 4; i++) {
        printf("Element[%d]: HW=0x%016llX, EMU=0x%016llX, REF=0x%016llX", i, result_hw[i], result_emu[i], result_ref[i]);

        if (result_hw[i] != result_ref[i]) random_hw_vs_ref = 0;
        if (result_emu[i] != result_ref[i]) random_emu_vs_ref = 0;
        if (result_hw[i] != result_emu[i]) random_hw_vs_emu = 0;

        printf(result_hw[i] == result_ref[i] && result_emu[i] == result_ref[i] ? " ✓\n" : " ✗\n");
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

// Assembly build commands example:
// as -o vpandq_func.o vpandq_func.s -64
// as -o vpandq_emu.o  vpandq_emu.s  -64
// gcc -o vpandq_avx512 vpandq_avx512.c vpandq_func.o vpandq_emu.o -mavx512f -mavx512bw -g 