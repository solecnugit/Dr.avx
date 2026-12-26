#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Declare the assembly function
// void vprorq_func(unsigned long *data_array, unsigned long *result_array);
// Note: shift count is fixed to 3 in assembly function
void vprorq_func(uint64_t *data_array, uint64_t *result_array);

// Emulation function for vprorq (rotate right 64-bit elements)
void vprorq_emu(uint64_t *data_array, unsigned char shift_count, uint64_t *result_array)
{
    // vprorq performs rotate right on 64-bit elements
    // For 128-bit register (xmm), we have 2 x 64-bit elements
    for (int i = 0; i < 2; i++) {
        uint64_t value = data_array[i];
        // Rotate right: take low bits that will be shifted out and put them at high end
        shift_count = shift_count & 0x3F; // Mask to 6 bits (0-63)
        result_array[i] = (value >> shift_count) | (value << (64 - shift_count));
    }
}

int main() {
    // Define and initialize test data (2 x 64-bit elements for xmm register)
    uint64_t data_array[2] = {0x123456789ABCDEF0ULL, 0xFEDCBA9876543210ULL};
    
    // Test with random data
    srand(1);
    for (int i = 0; i < 2; i++) {
        data_array[i] = ((uint64_t)rand() << 32) | rand();
    }

    printf("data_array: ");
    for (int i = 0; i < 2; i++) {
        printf("0x%016lX ", data_array[i]);
    }
    printf("\n");

    // Fixed shift count (as implemented in assembly)
    unsigned char shift_count = 3;
    
    uint64_t result_array1[2]; // Assembly result
    uint64_t result_array2[2]; // Emulation result

    printf("\n=== Test: shift_count = %d ===\n", shift_count);

    // Call the assembly function
    vprorq_func(data_array, result_array1);
    
    // Call the emulation function
    vprorq_emu(data_array, shift_count, result_array2);

    printf("Assembly result:  ");
    for (int i = 0; i < 2; i++) {
        printf("0x%016lX ", result_array1[i]);
    }
    printf("\n");

    printf("Emulation result: ");
    for (int i = 0; i < 2; i++) {
        printf("0x%016lX ", result_array2[i]);
    }
    printf("\n");

    // Compare results
    int mismatch = 0;
    for (int i = 0; i < 2; i++) {
        if (result_array1[i] != result_array2[i]) {
            printf("MISMATCH at element %d: assembly=0x%016lX, emulation=0x%016lX\n", 
                   i, result_array1[i], result_array2[i]);
            mismatch = 1;
        }
    }
    
    if (!mismatch) {
        printf("✓ Test PASSED\n");
    } else {
        printf("✗ Test FAILED\n");
    }

    // Additional test with known values to verify rotate right operation
    printf("\n=== Manual verification test ===\n");
    uint64_t test_data[2] = {0x8000000000000001ULL, 0x4000000000000002ULL};
    uint64_t test_result1[2], test_result2[2];
    
    printf("Input data: 0x%016lX 0x%016lX\n", test_data[0], test_data[1]);
    
    vprorq_func(test_data, test_result1);
    vprorq_emu(test_data, 3, test_result2);
    
    printf("Assembly:   0x%016lX 0x%016lX\n", test_result1[0], test_result1[1]);
    printf("Emulation:  0x%016lX 0x%016lX\n", test_result2[0], test_result2[1]);
    
    // For 0x8000000000000001 rotated right by 3:
    // Original: 1000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0001
    // Rotated:  001  1000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000
    // Result:   0010 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000
    // Which is: 0x2000000000000000
    
    return 0;
}

// # Assemble the assembly code
// as -o vprorq_func.o vprorq_func.s

// # Compile the C code and link with the object file
// gcc -o vprorq_avx512 vprorq_avx512.c vprorq_func.o -mavx512f -mavx512bw
