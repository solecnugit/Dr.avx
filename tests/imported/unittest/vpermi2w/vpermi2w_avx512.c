#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Declare the assembly function
// void vpermt2w_func(char *data_array, char *index_array, char *mem_array,
//                    int mask_value, unsigned short *result_array);

// vpermt2w  %ymm4, %ymm3, %ymm0{%k1} # Perform vpermt2w
void vpermi2w_func(unsigned short *data_array, unsigned short *index_array,
                  unsigned short *mem_array, int mask_value,
                  unsigned short *result_array);

// New function for memory operand pattern with mask
void vpermi2w_func_mem(unsigned short *data_array, unsigned short *index_array,
                      unsigned short *mem_array, int mask_value,
                      unsigned short *result_array);

// External declaration for the assembly emulation function
void vpermi2w_emu(unsigned short *data_array, unsigned short *index_array,
                  unsigned short *mem_array, int mask_value,
                  unsigned short *result_array);

// C implementation for reference/debugging
void vpermi2w_c_impl(unsigned short *data_array, unsigned short *index_array,
                    unsigned short *mem_array, int mask_value,
                    unsigned short *result_array)
{
    for (int i = 0; i < 16; i++) {
        unsigned int idx = index_array[i];
        if (idx & 0x10) { // Check bit 4 (0x10)
            result_array[i] = mem_array[idx & 0xF];
        } else {
            result_array[i] = data_array[idx & 0xF];
        }
    }
}

int main() {
  // Define and initialize test data
  unsigned short data_array[16] = {100, 101, 102, 103, 104, 105, 106, 107,
                                   108, 109, 110, 111, 112, 113, 114, 115};

  unsigned short index_array[16] = {31, 15, 30, 14, 29, 13, 28, 12,
                                    27, 11, 26, 10, 25, 9,  24, 8};

  unsigned short mem_array[16] = {0, 1, 2,  3,  4,  5,  6,  7,
                                  8, 9, 10, 11, 12, 13, 14, 15};
  
  // random index
  srand(1);
  for (int i = 0; i < 16; i++) {
    data_array[i] = (unsigned short)(rand() & 0x7FFF);
    mem_array[i] = (unsigned short)(rand() & 0x7FFF);
    index_array[i] = rand() % 32;
  }


  // memset(mem_array, 0x1a, 8);

  printf("data_array: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", data_array[i]);
  }
  printf("\n");


  printf("mem_array: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", mem_array[i]);
  }
  printf("\n");
 
  printf("index_array: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", index_array[i]);
  }
  printf("\n");

  int k_value = 0xffff; // Mask value

  unsigned short result_hw[16];      // Hardware result (register version)
  unsigned short result_hw_mem[16];  // Hardware result (memory version)
  unsigned short result_emu[16];     // Assembly emulation result
  unsigned short result_c[16];       // C implementation result

  // Call the hardware implementation (register version)
  vpermi2w_func(data_array, index_array, mem_array, k_value, result_hw);
  
  // Call the hardware implementation (memory version)
  vpermi2w_func_mem(data_array, index_array, mem_array, k_value, result_hw_mem);
  
  // Call the assembly emulation
  vpermi2w_emu(data_array, index_array, mem_array, k_value, result_emu);
  
  // Call the C implementation
  vpermi2w_c_impl(data_array, index_array, mem_array, k_value, result_c);

  // Print results
  printf("\nResults:\n");
  printf("Hardware (reg): ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_hw[i]);
  }
  printf("\n");

  printf("Hardware (mem): ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_hw_mem[i]);
  }
  printf("\n");

  printf("ASM Emulation: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_emu[i]);
  }
  printf("\n");

  printf("C Implementation: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_c[i]);
  }
  printf("\n");

  // Check for errors
  int asm_errors = 0;
  int c_errors = 0;
  int mem_errors = 0;
  
  for (int i = 0; i < 16; i++) {
    if (result_hw[i] != result_emu[i]) {
      printf("ASM Emulation mismatch at index %d: HW=%d, ASM=%d\n", 
             i, result_hw[i], result_emu[i]);
      asm_errors++;
    }
    
    if (result_hw[i] != result_c[i]) {
      printf("C Implementation mismatch at index %d: HW=%d, C=%d\n", 
             i, result_hw[i], result_c[i]);
      c_errors++;
    }
    
    if (result_hw[i] != result_hw_mem[i]) {
      printf("Memory version mismatch at index %d: REG=%d, MEM=%d\n", 
             i, result_hw[i], result_hw_mem[i]);
      mem_errors++;
    }
  }
  
  // Report summary
  printf("\nSummary:\n");
  if (asm_errors == 0) {
    printf("ASM Emulation: PASSED\n");
  } else {
    printf("ASM Emulation: FAILED with %d errors\n", asm_errors);
  }
  
  if (c_errors == 0) {
    printf("C Implementation: PASSED\n");
  } else {
    printf("C Implementation: FAILED with %d errors\n", c_errors);
  }
  
  if (mem_errors == 0) {
    printf("Memory version: PASSED\n");
  } else {
    printf("Memory version: FAILED with %d errors\n", mem_errors);
  }
  
  return (asm_errors > 0 || c_errors > 0 || mem_errors > 0) ? 1 : 0;
}

// # Assemble the assembly code
// as -o vpermi2w_func.o vpermi2w_func.s

// emulation
// as -o vpermi2w_emu.o vpermi2w_emu.s

// # Compile the C code and link with the object file
// gcc -o vpermi2w_avx512 vpermi2w_avx512.c vpermi2w_func.o -mavx512f -mavx512bw

// emulation
// gcc -o vpermi2w_avx512 vpermi2w_avx512.c  vpermi2w_func.o vpermi2w_emu.o -mavx512f -mavx512bw