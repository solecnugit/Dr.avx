#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Declare the assembly function
// void vpxord_func(uint32_t *data_array, uint32_t *result_array);
// Note: This function XORs the input with itself (should result in all zeros)
void vpxord_func(uint32_t *data_array, uint32_t *result_array);

// Emulation function for vpxord (XOR packed 32-bit elements)
void vpxord_emu(uint32_t *data_array1, uint32_t *data_array2, uint32_t *result_array)
{
    // vpxord performs XOR on packed 32-bit elements
    // For 128-bit register (xmm), we have 4 x 32-bit elements
    for (int i = 0; i < 4; i++) {
        result_array[i] = data_array1[i] ^ data_array2[i];
    }
}

int main() {
    // Define and initialize test data (4 x 32-bit elements for xmm register)
    uint32_t data_array[4] = {0x12345678, 0x9ABCDEF0, 0xFEDCBA98, 0x76543210};
    
    // Test with random data
    srand(1);
    for (int i = 0; i < 4; i++) {
        data_array[i] = rand();
    }

    printf("data_array: ");
    for (int i = 0; i < 4; i++) {
        printf("0x%08X ", data_array[i]);
    }
    printf("\n");

    uint32_t result_array1[4]; // Assembly result
    uint32_t result_array2[4]; // Emulation result (XOR with itself)

    printf("\n=== Test: vpxord data_array ^ data_array ===\n");

    // Call the assembly function (XORs data with itself)
    vpxord_func(data_array, result_array1);
    
    // Call the emulation function (XOR data with itself)
    vpxord_emu(data_array, data_array, result_array2);

    printf("Assembly result:  ");
    for (int i = 0; i < 4; i++) {
        printf("0x%08X ", result_array1[i]);
    }
    printf("\n");

    printf("Emulation result: ");
    for (int i = 0; i < 4; i++) {
        printf("0x%08X ", result_array2[i]);
    }
    printf("\n");

    // Compare results
    int mismatch = 0;
    for (int i = 0; i < 4; i++) {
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

    // Additional test: verify that XOR with itself always produces zero
    printf("\n=== Manual verification test ===\n");
    uint32_t test_data[4] = {0xFFFFFFFF, 0x12345678, 0xABCDEF00, 0x00000001};
    uint32_t test_result1[4], test_result2[4];
    
    printf("Input data: 0x%08X 0x%08X 0x%08X 0x%08X\n", 
           test_data[0], test_data[1], test_data[2], test_data[3]);
    
    vpxord_func(test_data, test_result1);
    vpxord_emu(test_data, test_data, test_result2);
    
    printf("Assembly:   0x%08X 0x%08X 0x%08X 0x%08X\n", 
           test_result1[0], test_result1[1], test_result1[2], test_result1[3]);
    printf("Emulation:  0x%08X 0x%08X 0x%08X 0x%08X\n", 
           test_result2[0], test_result2[1], test_result2[2], test_result2[3]);
    
    // Any value XORed with itself should be 0x00000000
    printf("Expected:   0x00000000 0x00000000 0x00000000 0x00000000\n");
    
    return 0;
}

// # Assemble the assembly code
// as -o vpxord_func.o vpxord_func.s

// # Compile the C code and link with the object file
// gcc -o vpxord_avx512 vpxord_avx512.c vpxord_func.o -mavx512f -mavx512bw