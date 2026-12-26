#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Declare the assembly functions
void vpsrad_merge_func(int32_t *data_array, int32_t *result_array, int32_t *merge_array, uint8_t mask_value);
void vpsrad_zero_mask_func(int32_t *data_array, int32_t *result_array, uint8_t mask_value);

// Emulation function for vpsrad with merge masking
void vpsrad_merge_emu(int32_t *data_array, int32_t *merge_array, unsigned char shift_count, uint8_t mask, int32_t *result_array)
{
    // vpsrad performs shift right arithmetic on 32-bit elements
    // For 256-bit register (ymm), we have 8 x 32-bit elements
    for (int i = 0; i < 8; i++) {
        // Check if the corresponding bit in the mask is set
        if (mask & (1 << i)) {
            int32_t value = data_array[i];
            // Shift right arithmetic: preserve sign bit
            result_array[i] = value >> shift_count;
        } else {
            // If mask bit is not set, keep the merge value
            result_array[i] = merge_array[i];
        }
    }
}

// Emulation function for vpsrad with zero masking
void vpsrad_zero_emu(int32_t *data_array, unsigned char shift_count, uint8_t mask, int32_t *result_array)
{
    // vpsrad performs shift right arithmetic on 32-bit elements
    // For 256-bit register (ymm), we have 8 x 32-bit elements
    for (int i = 0; i < 8; i++) {
        // Check if the corresponding bit in the mask is set
        if (mask & (1 << i)) {
            int32_t value = data_array[i];
            // Shift right arithmetic: preserve sign bit
            result_array[i] = value >> shift_count;
        } else {
            // If mask bit is not set, set to zero
            result_array[i] = 0;
        }
    }
}

// Helper function to print arrays
void print_array(const char *name, int32_t *array, int size) {
    printf("%s: ", name);
    for (int i = 0; i < size; i++) {
        printf("0x%08X ", array[i]);
    }
    printf("\n");
}

int main() {
    // Define and initialize test data (8 x 32-bit elements for ymm register)
    int32_t data_array[8] = {
        0x12345678, 0xFEDCBA98, 0x87654321, 0x01234567,
        0x89ABCDEF, 0x76543210, 0xFFFFFFFF, 0x7FFFFFFF
    };
    
    int32_t merge_array[8] = {
        0xAAAAAAAA, 0xBBBBBBBB, 0xCCCCCCCC, 0xDDDDDDDD,
        0xEEEEEEEE, 0xFFFFFFFF, 0x11111111, 0x22222222
    };
    
    // Test with random data including negative values
    srand(1);
    for (int i = 0; i < 8; i++) {
        data_array[i] = rand() - (RAND_MAX / 2); // Generate both positive and negative values
        merge_array[i] = rand() - (RAND_MAX / 2);
    }

    // Print input data
    print_array("data_array ", data_array, 8);
    print_array("merge_array", merge_array, 8);

    // Fixed shift count (as implemented in assembly)
    unsigned char shift_count = 3;
    
    // Test different mask values
    uint8_t masks[] = {0x0F, 0x55, 0xAA, 0xFF, 0x00};
    int num_masks = sizeof(masks) / sizeof(masks[0]);
    
    for (int m = 0; m < num_masks; m++) {
        uint8_t mask = masks[m];
        printf("\n=== Test with mask 0x%02X ===\n", mask);
        
        // Test merge masking
        printf("\n--- Merge masking ---\n");
        int32_t result_merge_asm[8];
        int32_t result_merge_emu[8];
        
        // Copy merge array to result for assembly test
        memcpy(result_merge_asm, merge_array, sizeof(result_merge_asm));
        
        // Call assembly function for merge masking
        vpsrad_merge_func(data_array, result_merge_asm, merge_array, mask);
        
        // Call emulation function for merge masking
        vpsrad_merge_emu(data_array, merge_array, shift_count, mask, result_merge_emu);
        
        // Print results
        print_array("Assembly  ", result_merge_asm, 8);
        print_array("Emulation ", result_merge_emu, 8);
        
        // Compare results
        int mismatch_merge = 0;
        for (int i = 0; i < 8; i++) {
            if (result_merge_asm[i] != result_merge_emu[i]) {
                printf("MISMATCH at element %d: assembly=0x%08X, emulation=0x%08X\n", 
                       i, result_merge_asm[i], result_merge_emu[i]);
                mismatch_merge = 1;
            }
        }
        
        if (!mismatch_merge) {
            printf("✓ Merge mask test PASSED\n");
        } else {
            printf("✗ Merge mask test FAILED\n");
        }
        
        // Test zero masking
        printf("\n--- Zero masking ---\n");
        int32_t result_zero_asm[8];
        int32_t result_zero_emu[8];
        
        // Call assembly function for zero masking
        vpsrad_zero_mask_func(data_array, result_zero_asm, mask);
        
        // Call emulation function for zero masking
        vpsrad_zero_emu(data_array, shift_count, mask, result_zero_emu);
        
        // Print results
        print_array("Assembly  ", result_zero_asm, 8);
        print_array("Emulation ", result_zero_emu, 8);
        
        // Compare results
        int mismatch_zero = 0;
        for (int i = 0; i < 8; i++) {
            if (result_zero_asm[i] != result_zero_emu[i]) {
                printf("MISMATCH at element %d: assembly=0x%08X, emulation=0x%08X\n", 
                       i, result_zero_asm[i], result_zero_emu[i]);
                mismatch_zero = 1;
            }
        }
        
        if (!mismatch_zero) {
            printf("✓ Zero mask test PASSED\n");
        } else {
            printf("✗ Zero mask test FAILED\n");
        }
    }
    
    return 0;
} 