#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

// Declare the assembly functions
void vprorq_merge_func(uint64_t *data_array, uint64_t *result_array, uint64_t *merge_array, uint8_t mask_value);
void vprorq_zero_mask_func(uint64_t *data_array, uint64_t *result_array, uint8_t mask_value);

// Emulation function for vprorq with merge masking
void vprorq_merge_emu(uint64_t *data_array, uint64_t *merge_array, unsigned char shift_count, uint8_t mask, uint64_t *result_array)
{
    for (int i = 0; i < 2; i++) {
        if (mask & (1 << i)) {
            // Apply rotation if mask bit is set
            uint64_t value = data_array[i];
            shift_count = shift_count & 0x3F;
            result_array[i] = (value >> shift_count) | (value << (64 - shift_count));
        } else {
            // Keep merge value if mask bit is not set
            result_array[i] = merge_array[i];
        }
    }
}

// Emulation function for vprorq with zero masking
void vprorq_zero_emu(uint64_t *data_array, unsigned char shift_count, uint8_t mask, uint64_t *result_array)
{
    for (int i = 0; i < 2; i++) {
        if (mask & (1 << i)) {
            // Apply rotation if mask bit is set
            uint64_t value = data_array[i];
            shift_count = shift_count & 0x3F;
            result_array[i] = (value >> shift_count) | (value << (64 - shift_count));
        } else {
            // Set to zero if mask bit is not set
            result_array[i] = 0;
        }
    }
}

void print_array(const char *name, uint64_t *array, int size) {
    printf("%s: ", name);
    for (int i = 0; i < size; i++) {
        printf("0x%016lX ", array[i]);
    }
    printf("\n");
}

int main() {
    printf("=== vprorq Mask Testing ===\n\n");
    
    // Test data
    uint64_t data_array[2] = {0x123456789ABCDEF0ULL, 0xFEDCBA9876543210ULL};
    uint64_t merge_array[2] = {0xAAAAAAAAAAAAAAAAULL, 0xBBBBBBBBBBBBBBBBULL};
    
    unsigned char shift_count = 3;
    
    print_array("Input data   ", data_array, 2);
    print_array("Merge data   ", merge_array, 2);
    printf("Shift count: %d\n\n", shift_count);
    
    // Test different mask values
    uint8_t test_masks[] = {0x00, 0x01, 0x02, 0x03};
    int num_masks = sizeof(test_masks) / sizeof(test_masks[0]);
    
    for (int m = 0; m < num_masks; m++) {
        uint8_t mask = test_masks[m];
        printf("=== Test with mask = 0x%02X (binary: %d%d) ===\n", 
               mask, (mask >> 1) & 1, mask & 1);
        
        // Test merge masking
        printf("\n--- Merge Masking Test ---\n");
        uint64_t result_merge_asm[2];
        uint64_t result_merge_emu[2];
        
        vprorq_merge_func(data_array, result_merge_asm, merge_array, mask);
        vprorq_merge_emu(data_array, merge_array, shift_count, mask, result_merge_emu);
        
        print_array("Assembly  ", result_merge_asm, 2);
        print_array("Emulation ", result_merge_emu, 2);
        
        int merge_match = 1;
        for (int i = 0; i < 2; i++) {
            if (result_merge_asm[i] != result_merge_emu[i]) {
                printf("MISMATCH at element %d\n", i);
                merge_match = 0;
            }
        }
        printf("Merge mask result: %s\n", merge_match ? "✓ PASSED" : "✗ FAILED");
        
        // Test zero masking
        printf("\n--- Zero Masking Test ---\n");
        uint64_t result_zero_asm[2];
        uint64_t result_zero_emu[2];
        
        vprorq_zero_mask_func(data_array, result_zero_asm, mask);
        vprorq_zero_emu(data_array, shift_count, mask, result_zero_emu);
        
        print_array("Assembly  ", result_zero_asm, 2);
        print_array("Emulation ", result_zero_emu, 2);
        
        int zero_match = 1;
        for (int i = 0; i < 2; i++) {
            if (result_zero_asm[i] != result_zero_emu[i]) {
                printf("MISMATCH at element %d\n", i);
                zero_match = 0;
            }
        }
        printf("Zero mask result: %s\n", zero_match ? "✓ PASSED" : "✗ FAILED");
        
        printf("\n==================================================\n");
    }
    
    // Manual verification for mask 0x01 (only first element)
    printf("\n=== Manual Verification (mask=0x01) ===\n");
    uint64_t test_data[2] = {0x8000000000000001ULL, 0x4000000000000002ULL};
    uint64_t test_merge[2] = {0x1111111111111111ULL, 0x2222222222222222ULL};
    uint64_t manual_result[2];
    
    vprorq_merge_func(test_data, manual_result, test_merge, 0x01);
    
    print_array("Test input", test_data, 2);
    print_array("Merge data", test_merge, 2);
    print_array("Result    ", manual_result, 2);
    
    // Expected: first element rotated (0x8000000000000001 >> 3 = 0x3000000000000000)
    //           second element unchanged (0x2222222222222222)
    printf("Expected: 0x3000000000000000 0x2222222222222222\n");
    
    return 0;
} 