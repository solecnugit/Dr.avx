#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Declare the assembly function
// void vpermt2d_func(char *data_array, char *index_array, char *mem_array,
//                    int mask_value, unsigned int *result_array);

// vpermt2d  %ymm4, %ymm3, %ymm0{%k1} # Perform vpermt2d 
void vpermt2d_func(unsigned int *data_array, unsigned int *index_array,
                  unsigned int *mem_array, int mask_value,
                  unsigned int *result_array);

void vpermt2d_emu(unsigned int *data_array, unsigned int *index_array,
                  unsigned int *mem_array, int mask_value,
                  unsigned int *result_array);
// {
//   for (int i = 0; i < 8; i++) {
//     // Check bit3 of index to select between data_array and mem_array
//     if (index_array[i] & 0b1000) {
//         // Select from mem_array when bit3 is set
//         result_array[i] = mem_array[index_array[i] & 0x7];
//     } else {
//         // Select from data_array when bit3 is clear
//         result_array[i] = data_array[index_array[i] & 0x7];
//     }
//   }
// }

int main() {
  // Define and initialize test data
  unsigned int data_array[8] = {100, 101, 102, 103, 104, 105, 106, 107};
  unsigned int index_array[8] = {15, 7, 14, 6, 13, 5, 12, 4};
  unsigned int mem_array[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  
  // Random initialization
  srand(1);
  for (int i = 0; i < 8; i++) {
    data_array[i] = (unsigned int)rand();
    mem_array[i] = (unsigned int)rand();
    index_array[i] = rand() % 16; // Values 0-15 to test both arrays
  }

  printf("data_array: ");
  for (int i = 0; i < 8; i++) {
    printf("%u ", data_array[i]);
  }
  printf("\n");

  printf("mem_array: ");
  for (int i = 0; i < 8; i++) {
    printf("%u ", mem_array[i]);
  }
  printf("\n");
 
  printf("index_array: ");
  for (int i = 0; i < 8; i++) {
    printf("%u ", index_array[i]);
  }
  printf("\n");

  int k_value = 0xff; // Mask value for 8 elements

  unsigned int result_array1[8];
  unsigned int result_array2[8];

  // Call both implementations
  vpermt2d_func(data_array, index_array, mem_array, k_value, result_array1);
  vpermt2d_emu(data_array, index_array, mem_array, k_value, result_array2);
  //               rdi          rsi         rdx         rcx          r8
  //               ymm0         ymm3        ymm4        k1           ymm0

  printf("-----------------\nresult_array1: ");
  for (int i = 0; i < 8; i++) {
    printf("%u ", result_array1[i]);
  }
  printf("\n");

  printf("result_array2: ");
  for (int i = 0; i < 8; i++) {
    printf("%u ", result_array2[i]);
  }
  printf("\n");

  // Compare results
  for (int i = 0; i < 8; i++) {
    if (result_array1[i] != result_array2[i]) {
      printf("Mismatch at index %d: result1=%u, result2=%u\n", 
             i, result_array1[i], result_array2[i]);
    }
  }
  return 0;
}

// # Assemble the assembly code
// as -o vpermt2d_func.o vpermt2d_func.s

// # Compile the C code and link with the object file
// gcc -o vpermt2d_avx512 vpermt2d_avx512.c vpermt2d_func.o -mavx512f

// emulation
// as -o vpermt2d_emu.o vpermt2d_emu.s

// # Compile the C code and link with the object file
// gcc -o vpermt2d_avx512 vpermt2d_avx512.c vpermt2d_func.o vpermt2d_emu.o -mavx512f