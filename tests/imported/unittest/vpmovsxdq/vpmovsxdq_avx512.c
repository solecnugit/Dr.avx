#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// vpmovsxdq sign-extends 32-bit integers to 64-bit integers
// Function prototypes for assembly implementations
void vpmovsxdq_func(uint32_t *source_array, uint64_t *dest_array, uint8_t mask_value);
void vpmovsxdq_emu(uint32_t *source_array, uint64_t *dest_array, uint8_t mask_value);

static bool run_test(uint32_t *source_data, int test_num) {
    uint64_t hw_dest_array[4];
    uint64_t ref_dest_array[4];

    // Initialize destination arrays with random values (though {k0} overwrites all lanes)
    for (int i = 0; i < 4; i++) {
        uint64_t rand_val = ((uint64_t)rand() << 32) | rand();
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;
    }

    printf("\n===== VPMOVSXDQ TEST %d =====\n", test_num);
    printf("Source (32-bit x2): 0x%08X 0x%08X\n", source_data[0], source_data[1]);

    // Compute reference using emulation
    vpmovsxdq_emu(source_data, ref_dest_array, 0x00);

    // Call the hardware function: instruction form `{%k0}` implies no masking
    vpmovsxdq_func(source_data, hw_dest_array, 0x00);

    printf("Hardware dest (64-bit x4): 0x%016lX 0x%016lX 0x%016lX 0x%016lX\n",
           hw_dest_array[0], hw_dest_array[1], hw_dest_array[2], hw_dest_array[3]);
    printf("Reference dest (64-bit x4): 0x%016lX 0x%016lX 0x%016lX 0x%016lX\n",
           ref_dest_array[0], ref_dest_array[1], ref_dest_array[2], ref_dest_array[3]);

    bool pass = (hw_dest_array[0] == ref_dest_array[0]) &&
                (hw_dest_array[1] == ref_dest_array[1]) &&
                (hw_dest_array[2] == ref_dest_array[2]) &&
                (hw_dest_array[3] == ref_dest_array[3]);

    return pass;
}

static uint32_t rand_uint32(void) {
    return ((uint32_t)rand() << 16) ^ (uint32_t)rand();
}

int main() {
    srand(1);

    const int NUM_TESTS = 8;
    bool all_pass = true;

    // A few deterministic edge cases
    uint32_t cases[][2] = {
        {0x00000000u, 0x00000000u},
        {0x7FFFFFFFu, 0x7FFFFFFFu},
        {0x80000000u, 0xFFFFFFFFu},
        {0xFFFFFFFFu, 0x80000000u}
    };    

    for (int i = 0; i < 4; i++) {
        uint32_t src[2] = { cases[i][0], cases[i][1] };
        if (!run_test(src, i + 1)) all_pass = false;
    }

    for (int t = 5; t <= NUM_TESTS; t++) {
        uint32_t src[2] = { rand_uint32(), rand_uint32() };
        if (!run_test(src, t)) all_pass = false;
    }

    printf("\n================================\n");
    if (all_pass) {
        printf("ALL %d TESTS PASSED: Hardware and reference results match!\n", NUM_TESTS);
    } else {
        printf("TESTS FAILED: Hardware and reference results don't match!\n");
    }
    printf("================================\n");

    return all_pass ? 0 : 1;
}


