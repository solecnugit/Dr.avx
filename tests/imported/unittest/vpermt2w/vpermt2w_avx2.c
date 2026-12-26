#include <stdio.h>
#include <immintrin.h>

int main() {
    unsigned short data_array[16] = {
        0x0010, 0x0020, 0x0030, 0x0040,
        0x0050, 0x0060, 0x0070, 0x0080,
        0x0090, 0x00A0, 0x00B0, 0x00C0,
        0x00D0, 0x00E0, 0x00F0, 0x0100
    };
    
    unsigned short index_array[16] = {
        0x8001, 0x0002, 0x8003, 0x0004,
        0x8005, 0x0006, 0x8007, 0x0008,
        0x8009, 0x000A, 0x000B, 0x000C,
        0x800D, 0x000E, 0x800F, 0x0010
    };
    
    unsigned short mem_array[16] = {
        0x1010, 0x1020, 0x1030, 0x1040,
        0x1050, 0x1060, 0x1070, 0x1080,
        0x1090, 0x10A0, 0x10B0, 0x10C0,
        0x10D0, 0x10E0, 0x10F0, 0x1100
    };
    
    unsigned short k0_value = 0xAAAA; // Mask value

    unsigned short result_array[16];

    asm volatile (
        "movzwl %[k0_value], %%eax\n\t"
        "subq $96, %%rsp\n\t" // Allocate space on stack

        "vmovdqu %[data_input], %%ymm0\n\t"
        "vmovdqu %%ymm0, (%%rsp)\n\t"
        "vmovdqu %[index_input], %%ymm1\n\t"
        "vmovdqu %%ymm1, 32(%%rsp)\n\t"
        "vmovdqu %[mem_input], %%ymm2\n\t"
        "vmovdqu %%ymm2, 64(%%rsp)\n\t"

        "xor %%ecx, %%ecx\n\t"         // i = 0

        ".loop_start_translated:\n\t"
        "cmp $16, %%ecx\n\t"
        "jge .loop_end_translated\n\t"            // if i >= 16, exit loop

        "bt %%ecx, %%eax\n\t"          // Check k0[ecx]
        "jnc .next_iteration_translated\n\t"      // If k0 bit is 0, skip

        "movzwl (%%rsp,%%rcx,2), %%edx\n\t"    // Load index = data_array[i]
        "mov %%edx, %%ebx\n\t"
        "shr $15, %%ebx\n\t"                   // high_bit = (index >> 15)
        "and $0xF, %%edx\n\t"                  // idx = index & 0xF

        "cmp $0, %%ebx\n\t"                    // if high_bit == 0
        "je .select_src1_translated\n\t"

        ".select_src2_translated:\n\t"
        "movzwl 64(%%rsp,%%rdx,2), %%ebx\n\t"  // value = mem_array[idx]
        "jmp .store_value_translated\n\t"

        ".select_src1_translated:\n\t"
        "movzwl 32(%%rsp,%%rdx,2), %%ebx\n\t"  // value = index_array[idx]

        ".store_value_translated:\n\t"
        "movw %%bx, (%%rsp,%%rcx,2)\n\t"       // Store value to result

        ".next_iteration_translated:\n\t"
        "inc %%ecx\n\t"
        "jmp .loop_start_translated\n\t"

        ".loop_end_translated:\n\t"
        "vmovdqu (%%rsp), %%ymm0\n\t"          // Load result into ymm0
        "addq $96, %%rsp\n\t"                  // Deallocate stack space

        "vmovdqu %%ymm0, %[result_output]\n\t" // Store result into result_array

        : [result_output] "=m" (result_array)
        : [k0_value] "m" (k0_value),
          [data_input] "m" (data_array),
          [index_input] "m" (index_array),
          [mem_input] "m" (mem_array)
        : "rax", "rbx", "rcx", "rdx", "ymm0", "ymm1", "ymm2", "memory"
    );

    for (int i = 0; i < 16; i++) {
        printf("%04X\n", result_array[i]);
    }

    return 0;
}