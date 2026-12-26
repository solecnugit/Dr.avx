#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Declare the assembly functions
// vpxord with merge masking: masked elements keep original value, unmasked elements get XOR result (0)
void vpxord_merge_func(uint32_t *data_array, uint32_t *result_array, uint32_t *merge_array, uint8_t mask_value);

// vpxord with zero masking: masked elements get XOR result (0), unmasked elements become zero
void vpxord_zero_mask_func(uint32_t *data_array, uint32_t *result_array, uint8_t mask_value);

// Emulation function for vpxord with merge masking
void vpxord_merge_emu(uint32_t *data_array, uint32_t *merge_array, uint8_t mask, uint32_t *result_array)
{
    // vpxord with merge masking: 
    // If mask bit is 1: result[i] = data_array[i] ^ data_array[i] = 0
    // If mask bit is 0: result[i] = merge_array[i] (keep original)
    for (int i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            // Mask bit is 1: perform XOR operation (result is 0)
            result_array[i] = 0;
        } else {
            // Mask bit is 0: keep merge value
            result_array[i] = merge_array[i];
        }
    }
}

// Emulation function for vpxord with zero masking
void vpxord_zero_emu(uint32_t *data_array, uint8_t mask, uint32_t *result_array)
{
    // vpxord with zero masking:
    // If mask bit is 1: result[i] = data_array[i] ^ data_array[i] = 0
    // If mask bit is 0: result[i] = 0 (zero out)
    for (int i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            // Mask bit is 1: perform XOR operation (result is 0)
            result_array[i] = 0;
        } else {
            // Mask bit is 0: zero out
            result_array[i] = 0;
        }
    }
}

void print_array(const char *name, uint32_t *array, int size) {
    printf("%s: ", name);
    for (int i = 0; i < size; i++) {
        printf("0x%08X ", array[i]);
    }
    printf("\n");
}

int main() {
    // Test data
    uint32_t data_array[4] = {0x12345678, 0x9ABCDEF0, 0xFEDCBA98, 0x76543210};
    uint32_t merge_array[4] = {0xAAAAAAAA, 0xBBBBBBBB, 0xCCCCCCCC, 0xDDDDDDDD};
    
    printf("=== VPXORD Mask Testing ===\n");
    print_array("Input data", data_array, 4);
    print_array("Merge data", merge_array, 4);
    
    // Test different mask values
    uint8_t test_masks[] = {0x00, 0x01, 0x05, 0x0A, 0x0F};
    int num_masks = sizeof(test_masks) / sizeof(test_masks[0]);
    
    for (int m = 0; m < num_masks; m++) {
        uint8_t mask = test_masks[m];
        printf("\n=== Test mask: 0x%02X (binary: ", mask);
        for (int i = 3; i >= 0; i--) {
            printf("%d", (mask >> i) & 1);
        }
        printf(") ===\n");
        
        // Test merge masking
        uint32_t result_asm[4], result_emu[4];
        
        vpxord_merge_func(data_array, result_asm, merge_array, mask);
        vpxord_merge_emu(data_array, merge_array, mask, result_emu);
        
        print_array("ASM merge ", result_asm, 4);
        print_array("EMU merge ", result_emu, 4);
        
        // Compare results
        int mismatch = 0;
        for (int i = 0; i < 4; i++) {
            if (result_asm[i] != result_emu[i]) {
                printf("MISMATCH at element %d: asm=0x%08X, emu=0x%08X\n", 
                       i, result_asm[i], result_emu[i]);
                mismatch = 1;
            }
        }
        
        if (!mismatch) {
            printf("✓ Merge mask test PASSED\n");
        } else {
            printf("✗ Merge mask test FAILED\n");
        }
        
        // Test zero masking
        vpxord_zero_mask_func(data_array, result_asm, mask);
        vpxord_zero_emu(data_array, mask, result_emu);
        
        print_array("ASM zero  ", result_asm, 4);
        print_array("EMU zero  ", result_emu, 4);
        
        mismatch = 0;
        for (int i = 0; i < 4; i++) {
            if (result_asm[i] != result_emu[i]) {
                printf("MISMATCH at element %d: asm=0x%08X, emu=0x%08X\n", 
                       i, result_asm[i], result_emu[i]);
                mismatch = 1;
            }
        }
        
        if (!mismatch) {
            printf("✓ Zero mask test PASSED\n");
        } else {
            printf("✗ Zero mask test FAILED\n");
        }
    }
    
    printf("\n=== Explanation ===\n");
    printf("vpxord {%%k0} %%xmm29, %%xmm29, %%xmm29 means:\n");
    printf("- XOR %%xmm29 with itself (normally results in 0)\n");
    printf("- Use mask %%k0 to control which elements are updated\n");
    printf("- Merge masking: mask bit 1 = perform XOR (get 0), mask bit 0 = keep original\n");
    printf("- Zero masking: mask bit 1 = perform XOR (get 0), mask bit 0 = zero out\n");
    
    return 0;
}

// # Assemble the assembly code
// as -o vpxord_merge_func.o vpxord_merge_func.s

// # Compile the C code and link with the object file  
// gcc -o vpxord_mask_test vpxord_mask_test.c vpxord_merge_func.o -mavx512f -mavx512bw 