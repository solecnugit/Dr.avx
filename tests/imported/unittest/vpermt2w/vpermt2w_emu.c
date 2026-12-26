#include <stdio.h>

void vpermt2w_emu(unsigned short *data_array, unsigned short *index_array,
                  unsigned short *mem_array, int mask_value,
                  unsigned short *result_array)
{
    for (int i = 0; i < 16; i++) {
        printf("index_array[%d]: %d, index_array[i] & 0b1111: %d\n", i, index_array[i], index_array[i] & 0b1111);
        if ((index_array[i] >> 5 & 1)) { // select from 
            result_array[i] = data_array[index_array[i] & 0b1111];
        } else {
            result_array[i] = mem_array[index_array[i] & 0b1111];
        }
    }
}

int main() {
  // Define and initialize test data
  // char data_array[32] = {100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110,
  //                        111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121,
  //                        122, 123, 124, 125, 126, 127, 128, 129, 130, 131};

  unsigned short data_array[16] = {100, 101, 102, 103, 104, 105, 106, 107,
                                   108, 109, 110, 111, 112, 113, 114, 115};

  // index kind one
  // unsigned short index_array[16] = {31, 15, 30, 14, 29, 13, 28, 12,
  //                                   27, 11, 26, 10, 25, 9,  24, 8};

  // index kind two
  unsigned short index_array[16] = {16, 15, 17, 14, 18, 13, 19, 12,
                                    20, 11, 21, 10, 22, 9,  23, 8};

  unsigned short mem_array[16] = {0, 1, 2,  3,  4,  5,  6,  7,
                                  8, 9, 10, 11, 12, 13, 14, 15};

  // memset(mem_array, 0x1a, 8);

  // printf("data_array: ");
  // for (int i = 0; i < 16; i++) {
  //   printf("%d ", data_array[i]);
  // }
  // printf("\n");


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

  unsigned short result_array[16];

  // Call the C function which emulates the AVX512 vpermt2w instruction
  vpermt2w_emu(data_array, index_array, mem_array, k_value, result_array);
  //               rdi          rsi         rdx                  rcx          r8
  //               ymm0         ymm3        ymm4                 k1 ymm0
  // Print the result

  printf("result_array: ");
  for (int i = 0; i < 16; i++) {
    printf("%d ", result_array[i]);
  }
  printf("\n");
  return 0;
}

// # Assemble the assembly code
// as -o vpermt2w_func.o vpermt2w_func.s

// # Compile the C code and link with the object file
// gcc -o vpermt2w_emu vpermt2w_emu.c