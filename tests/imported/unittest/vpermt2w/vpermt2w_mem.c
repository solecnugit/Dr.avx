#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Declare the assembly function with appropriate signature
void vpermt2w_mem_func(unsigned short *data_array, unsigned short *index_array,
                      void *mem_base, size_t mem_index, int mask_value,
                      unsigned short *result_array);

// Emulation function to verify the results
void vpermt2w_mem_emu(unsigned short *data_array, unsigned short *index_array,
                     unsigned short *mem_array, int mask_value,
                     unsigned short *result_array)
{
  for (int i = 0; i < 16; i++) {
    if (index_array[i] & 0b10000) {
        // Select from mem_array when bit 4 is set
        result_array[i] = mem_array[index_array[i] & 0x0F];
    } else {
        // Select from data_array when bit 4 is clear
        result_array[i] = data_array[index_array[i] & 0x0F];
    }
  }
}

int main() {
  // Allocate memory with aligned buffer for proper AVX access
  const size_t buffer_size = 1024;  // Generous buffer to work with
  unsigned short *buffer = (unsigned short *)aligned_alloc(32, buffer_size * sizeof(unsigned short));
  if (!buffer) {
    printf("Memory allocation failed\n");
    return 1;
  }

  // Initialize random data in the buffer
  srand(1);
  for (size_t i = 0; i < buffer_size; i++) {
    buffer[i] = (unsigned short)(rand() & 0x7FFF);
  }

  // Define test data
  unsigned short data_array[16];
  unsigned short index_array[16];
  unsigned short *mem_array;
  
  // Fill data and index arrays with random values
  for (int i = 0; i < 16; i++) {
    data_array[i] = (unsigned short)(rand() & 0x7FFF);
    index_array[i] = rand() % 32;  // Values 0-31 for indexes
  }

  // Setup memory addressing
  // We'll set r12 (mem_base) to point to our buffer
  // and rax (mem_index) to a value that ensures 0x20(%r12,%rax,2) is valid
  void *mem_base = buffer;  // This will be loaded into r12
  size_t mem_index = 16;    // This will be loaded into rax
  
  // Calculate the actual memory location that will be accessed
  // Address = mem_base + mem_index * 2 + 0x20
  mem_array = (unsigned short *)((char *)mem_base + mem_index * 2 + 0x20);
  
  // Now we know mem_array points to where the instruction will load from
  // Let's put some recognizable values there
  for (int i = 0; i < 16; i++) {
    mem_array[i] = 20000 + i;  // Values that are easily distinguishable
  }

  // Print test data
  printf("data_array: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", data_array[i]);
  }
  printf("\n");

  printf("mem_array at offset 0x20+%zu*2: ", mem_index);
  for (int i = 0; i < 16; i++) {
    printf("%d ", mem_array[i]);
  }
  printf("\n");
 
  printf("index_array: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", index_array[i]);
  }
  printf("\n");

  // Create result arrays
  unsigned short result_asm[16] = {0};  // For assembly function result
  unsigned short result_emu[16] = {0};  // For emulation result

  int mask_value = 0xffff;  // Full mask value

  // Call assembly function with memory operand pattern
  vpermt2w_mem_func(data_array, index_array, mem_base, mem_index, mask_value, result_asm);
  
  // Call emulation function for comparison
  vpermt2w_mem_emu(data_array, index_array, mem_array, mask_value, result_emu);

  // Compare and print results
  printf("\nAssembly result: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_asm[i]);
  }
  printf("\n");

  printf("Emulation result: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_emu[i]);
  }
  printf("\n");

  // Check for differences
  int differences = 0;
  for (int i = 0; i < 16; i++) {
    if (result_asm[i] != result_emu[i]) {
      printf("Difference at index %d: asm=%d, emu=%d\n", i, result_asm[i], result_emu[i]);
      differences++;
    }
  }

  if (differences == 0) {
    printf("Test PASSED! Assembly and emulation results match.\n");
  } else {
    printf("Test FAILED! Found %d differences.\n", differences);
  }

  // Free allocated memory
  free(buffer);
  return 0;
} 