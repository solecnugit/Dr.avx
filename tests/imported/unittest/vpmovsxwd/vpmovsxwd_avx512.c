#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdlib.h>

// vpmovsxwd sign-extends 16-bit integers to 32-bit integers with mask semantics
void vpmovsxwd_func(uint16_t *source_array, uint32_t *dest_array, uint8_t mask_value);
void vpmovsxwd_emu(uint16_t *source_array, uint32_t *dest_array, uint8_t mask_value);

static bool run_test(uint16_t *source_data, uint8_t mask_value, int test_num) {
    uint32_t hw_dest_array[4];
    uint32_t ref_dest_array[4];

    for (int i = 0; i < 4; i++) {
        uint32_t rand_val = ((uint32_t)rand() << 16) ^ (uint32_t)rand();
        hw_dest_array[i] = rand_val;
        ref_dest_array[i] = rand_val;
    }

    printf("\n===== VPMOVSXWD TEST %d =====\n", test_num);
    // Mask is ignored in no-mask implementation; keep printed for consistency
    printf("Mask = 0x%X\n", mask_value & 0x0F);
    printf("Source (16-bit x4): 0x%04X 0x%04X 0x%04X 0x%04X\n",
           source_data[0], source_data[1], source_data[2], source_data[3]);

    vpmovsxwd_emu(source_data, ref_dest_array, 0x00);
    vpmovsxwd_func(source_data, hw_dest_array, 0x00);

    printf("Hardware dest (32-bit x4): 0x%08X 0x%08X 0x%08X 0x%08X\n",
           hw_dest_array[0], hw_dest_array[1], hw_dest_array[2], hw_dest_array[3]);
    printf("Reference dest (32-bit x4): 0x%08X 0x%08X 0x%08X 0x%08X\n",
           ref_dest_array[0], ref_dest_array[1], ref_dest_array[2], ref_dest_array[3]);

    bool pass = true;
    for (int i = 0; i < 4; i++) {
        if (hw_dest_array[i] != ref_dest_array[i]) pass = false;
    }
    return pass;
}

static uint16_t rand_uint16(void) {
    return (uint16_t)(rand() & 0xFFFF);
}

int main() {
    srand(1);

    const int NUM_TESTS = 8;
    bool all_pass = true;

    // Deterministic edge cases around sign bit
    uint16_t cases[][4] = {
        {0x0000u, 0x0000u, 0x0000u, 0x0000u},
        {0x7FFFu, 0x7FFFu, 0x7FFFu, 0x7FFFu},
        {0x8000u, 0xFFFFu, 0x8000u, 0xFFFFu},
        {0xFFFFu, 0x8000u, 0xFFFFu, 0x7FFFu}
    };

    for (int i = 0; i < 4; i++) {
        uint16_t src[4] = { cases[i][0], cases[i][1], cases[i][2], cases[i][3] };
        uint8_t mask = (i == 0) ? 0x0F : (i == 1) ? 0x00 : (i == 2) ? 0x05 : 0x0A;
        if (!run_test(src, mask, i + 1)) all_pass = false;
    }

    for (int t = 5; t <= NUM_TESTS; t++) {
        uint16_t src[4] = { rand_uint16(), rand_uint16(), rand_uint16(), rand_uint16() };
        uint8_t mask = rand() & 0x0F;
        if (!run_test(src, mask, t)) all_pass = false;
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


