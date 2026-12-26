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

int main() {
  // Define and initialize test data
  unsigned short data_array[16] = {100, 101, 102, 103, 104, 105, 106, 107,
                                   108, 109, 110, 111, 112, 113, 114, 115};

  unsigned short index_array[16] = {31, 15, 30, 14, 29, 13, 28, 12,
                                    27, 11, 26, 10, 25, 9,  24, 8};

  unsigned short mem_array[16] = {0, 1, 2,  3,  4,  5,  6,  7,
                                  8, 9, 10, 11, 12, 13, 14, 15};
  
  // random index
  // srand(1);
  // for (int i = 0; i < 16; i++) {
  //   data_array[i] = (unsigned short)(rand() & 0x7FFF);
  //   mem_array[i] = (unsigned short)(rand() & 0x7FFF);
  //   index_array[i] = rand() % 32;
  // }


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
  printf("--------------------------------\n");

  int k_value = 0xffff; // Mask value

  unsigned short result_array1[16];

  // Call the assembly function
  vpermt2w_func(data_array, index_array, mem_array, k_value, result_array1);

  printf("result_array1: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_array1[i]);
  }
  printf("\n");

  return 0;
}

// # Assemble the assembly code
// as -o vpermt2w_test.o vpermt2w_test.s

// # Compile the C code and link with the object file
// gcc -o vpermt2w_test vpermt2w_test.c vpermt2w_test.o -mavx512f -mavx512bw
