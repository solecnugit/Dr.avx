#include <immintrin.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Declare the assembly function
// void vpermt2w_func(char *data_array, char *index_array, char *mem_array,
//                    int mask_value, unsigned short *result_array);

// vpermt2w  %ymm4, %ymm3, %ymm0{%k1} # Perform vpermt2w
void vpermt2w_func(unsigned short *data_array, unsigned short *index_array,
                  unsigned short *mem_array, int mask_value,
                  unsigned short *result_array);

void vpermt2w_emu(unsigned short *data_array, unsigned short *index_array,
                  unsigned short *mem_array, int mask_value,
                  unsigned short *result_array)
{
  for (int i = 0; i < 16; i++) {
    // printf("------------iter %d -------------\n", i);
    // printf("index_array[%d] = %d\n", i, index_array[i]);
    if (index_array[i] & 0b10000) {
        // printf("idx bit5 is %d select from mem_array\n", index_array[i] & 0b10000);
        // select from %ymm4 == %rdx == mem_array
        result_array[i] = mem_array[index_array[i] & 0x0F];
    } else {
        // printf("idx bit5 is %d select from data_array\n", index_array[i] & 0b10000);
        // select from %ymm0 == %rdi == data_array
        result_array[i] = data_array[index_array[i] & 0x0F];
    }
    // printf("result_array[%d] = %d\n", i, result_array[i]);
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

  unsigned short result_array1[16];
  unsigned short result_array2[16];

  // Call the assembly function
  vpermt2w_func(data_array, index_array, mem_array, k_value, result_array1);
  vpermt2w_emu(data_array, index_array, mem_array, k_value, result_array2);
  //               rdi          rsi         rdx                  rcx          r8
  //               ymm0         ymm3        ymm4                 k1 ymm0
  // Print the result

  printf("-----------------\nresult_array1: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_array1[i]);
  }
  printf("\n");

  printf("result_array2: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_array2[i]);
  }
  printf("\n");

  for (int i = 0; i < 16; i++) {
    if (result_array1[i] != result_array2[i]) {
      printf("result_array1[%d] = %d, result_array2[%d] = %d\n", i, result_array1[i], i, result_array2[i]);
    }
  }
  return 0;
}

// # Assemble the assembly code
// as -o vpermt2w_func.o vpermt2w_func.s

// emulation
// as -o vpermt2w_emu.o vpermt2w_emu.s

// # Compile the C code and link with the object file
// gcc -o vpermt2w_avx512 vpermt2w_avx512.c vpermt2w_func.o -mavx512f -mavx512bw

// emulation
// gcc -o vpermt2w_avx512 vpermt2w_avx512.c  vpermt2w_func.o vpermt2w_emu.o -mavx512f -mavx512bw