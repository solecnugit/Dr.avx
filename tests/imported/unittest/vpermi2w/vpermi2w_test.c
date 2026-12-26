#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Declare the assembly functions
void vpermi2w_func(unsigned short *data_array, unsigned short *index_array,
                  unsigned short *mem_array, int mask_value,
                  unsigned short *result_array);

void vpermi2w_emu(unsigned short *data_array, unsigned short *index_array,
                 unsigned short *mem_array, int mask_value,
                 unsigned short *result_array);

// Reference C implementation for vpermi2w
void vpermi2w_ref(unsigned short *data_array, unsigned short *index_array,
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

// Function to print array content
void print_array(const char* name, unsigned short* array, int size) {
  printf("%s: ", name);
  for (int i = 0; i < size; i++) {
    printf("%d ", array[i]);
  }
  printf("\n");
}

// Function to check if two arrays are equal
int check_results(unsigned short* array1, unsigned short* array2, int size) {
  int errors = 0;
  for (int i = 0; i < size; i++) {
    if (array1[i] != array2[i]) {
      printf("Mismatch at index %d: expected %d, got %d\n", 
             i, array1[i], array2[i]);
      errors++;
    }
  }
  return errors;
}

int main(int argc, char** argv) {
  // Seed random number generator
  unsigned int seed = 1;
  if (argc > 1) {
    seed = atoi(argv[1]);
  }
  srand(seed);
  printf("Using seed: %u\n", seed);

  // Define test arrays
  unsigned short data_array[16];
  unsigned short index_array[16];
  unsigned short mem_array[16];
  unsigned short result_hw[16];   // Hardware result
  unsigned short result_emu[16];  // Emulation result
  unsigned short result_ref[16];  // Reference C implementation

  // Initialize arrays with random values
  for (int i = 0; i < 16; i++) {
    data_array[i] = (unsigned short)(rand() & 0x7FFF);
    mem_array[i] = (unsigned short)(rand() & 0x7FFF);
    index_array[i] = (unsigned short)(rand() & 0x1F); // Values 0-31
  }

  // Print input arrays
  print_array("data_array", data_array, 16);
  print_array("index_array", index_array, 16);
  print_array("mem_array", mem_array, 16);

  int k_value = 0xffff; // Mask value - all bits set

  // Call the hardware implementation
  vpermi2w_func(data_array, index_array, mem_array, k_value, result_hw);
  
  // Call the assembly emulation
  vpermi2w_emu(data_array, index_array, mem_array, k_value, result_emu);
  
  // Call the reference C implementation
  vpermi2w_ref(data_array, index_array, mem_array, k_value, result_ref);

  // Print results
  printf("\nResults:\n");
  print_array("Hardware", result_hw, 16);
  print_array("Emulation", result_emu, 16);
  print_array("Reference", result_ref, 16);
  
  // Check emulation against hardware
  printf("\nChecking emulation against hardware...\n");
  int emu_errors = check_results(result_hw, result_emu, 16);
  
  // Check reference against hardware
  printf("\nChecking reference against hardware...\n");
  int ref_errors = check_results(result_hw, result_ref, 16);
  
  // Report summary
  if (emu_errors == 0) {
    printf("\nEMULATION TEST PASSED!\n");
  } else {
    printf("\nEMULATION TEST FAILED: %d errors\n", emu_errors);
  }
  
  if (ref_errors == 0) {
    printf("REFERENCE TEST PASSED!\n");
  } else {
    printf("REFERENCE TEST FAILED: %d errors\n", ref_errors);
  }

  return (emu_errors > 0 || ref_errors > 0) ? 1 : 0;
} 