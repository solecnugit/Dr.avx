#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Declare the assembly function
// void vpsrad_func(int32_t *data_array, int32_t *result_array);
// Note: shift count is fixed to 3 in assembly function
void vpsrad_func(int32_t *data_array, int32_t *result_array);

// Emulation function for vpsrad (shift right arithmetic 32-bit elements)
void vpsrad_emu(int32_t *data_array, unsigned char shift_count, int32_t *result_array)
{
    // vpsrad performs shift right arithmetic on 32-bit elements
    // For 256-bit register (ymm), we have 8 x 32-bit elements
    for (int i = 0; i < 8; i++) {
        int32_t value = data_array[i];
        // Shift right arithmetic: preserve sign bit
        result_array[i] = value >> shift_count;
    }
}

int main() {
    // Define and initialize test data (8 x 32-bit elements for ymm register)
    int32_t data_array[8] = {
        0x12345678, 0xFEDCBA98, 0x87654321, 0x01234567,
        0x89ABCDEF, 0x76543210, 0xFFFFFFFF, 0x7FFFFFFF
    };
    
    // Test with random data including negative values
    srand(1);
    for (int i = 0; i < 8; i++) {
        data_array[i] = rand() - (RAND_MAX / 2); // Generate both positive and negative values
    }

    printf("data_array: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%08X ", data_array[i]);
    }
    printf("\n");

    // Fixed shift count (as implemented in assembly)
    unsigned char shift_count = 3;
    
    int32_t result_array1[8]; // Assembly result
    int32_t result_array2[8]; // Emulation result

    printf("\n=== Test: shift_count = %d ===\n", shift_count);

    // Call the assembly function
    vpsrad_func(data_array, result_array1);
    
    // Call the emulation function
    vpsrad_emu(data_array, shift_count, result_array2);

    printf("Assembly result:  ");
    for (int i = 0; i < 8; i++) {
        printf("0x%08X ", result_array1[i]);
    }
    printf("\n");

    printf("Emulation result: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%08X ", result_array2[i]);
    }
    printf("\n");

    // Compare results
    int mismatch = 0;
    for (int i = 0; i < 8; i++) {
        if (result_array1[i] != result_array2[i]) {
            printf("MISMATCH at element %d: assembly=0x%08X, emulation=0x%08X\n", 
                   i, result_array1[i], result_array2[i]);
            mismatch = 1;
        }
    }
    
    if (!mismatch) {
        printf("✓ Test PASSED\n");
    } else {
        printf("✗ Test FAILED\n");
    }

    // Additional test with known values to verify shift right arithmetic operation
    printf("\n=== Manual verification test ===\n");
    int32_t test_data[8] = {
        0x00000008,  // Positive number (8)
        0xFFFFFFF8,  // Negative number (-8)
        0x7FFFFFFF,  // Max positive int32
        0x80000000,  // Min negative int32
        0x0000000F,  // 15
        0xFFFFFFF0,  // -16
        0x00000001,  // 1
        0xFFFFFFFF   // -1
    };
    int32_t test_result1[8], test_result2[8];
    
    printf("Input data: ");
    for (int i = 0; i < 8; i++) {
        printf("0x%08X ", test_data[i]);
    }
    printf("\n");
    
    vpsrad_func(test_data, test_result1);
    vpsrad_emu(test_data, 3, test_result2);
    
    printf("Assembly:   ");
    for (int i = 0; i < 8; i++) {
        printf("0x%08X ", test_result1[i]);
    }
    printf("\n");
    
    printf("Emulation:  ");
    for (int i = 0; i < 8; i++) {
        printf("0x%08X ", test_result2[i]);
    }
    printf("\n");
    
    // Expected results after shift right arithmetic by 3:
    // 0x00000008 >> 3 = 0x00000001
    // 0xFFFFFFF8 >> 3 = 0xFFFFFFFE (sign extended)
    // 0x7FFFFFFF >> 3 = 0x0FFFFFFF
    // 0x80000000 >> 3 = 0xF0000000 (sign extended)
    // 0x0000000F >> 3 = 0x00000001
    // 0xFFFFFFF0 >> 3 = 0xFFFFFFFF (sign extended)
    // 0x00000001 >> 3 = 0x00000000
    // 0xFFFFFFFF >> 3 = 0xFFFFFFFF (sign extended)
    
    return 0;
}

// # Assemble the assembly code
// as -o vpsrad_func.o vpsrad_func.s

// # Compile the C code and link with the object file
// gcc -o vpsrad_avx512 vpsrad_avx512.c vpsrad_func.o -mavx512f -mavx512bw
