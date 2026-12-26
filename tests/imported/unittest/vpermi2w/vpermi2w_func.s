# File: vpermi2w_func.s

    .globl vpermi2w_func
    .type vpermi2w_func, @function
vpermi2w_func:
    # Input arguments:
    # rdi: data_array (pointer to unsigned short[16])
    # rsi: index_array (pointer to unsigned short[16])
    # rdx: mem_array (pointer to unsigned short[16])
    # rcx: mask_value (unsigned int)
    # r8:  result_array (pointer to unsigned short[16])

    vmovdqu   (%rdi), %ymm0       # Load data_array into ymm0
    vmovdqu   (%rsi), %ymm1       # Load index_array into ymm1
    vmovdqu   (%rdx), %ymm2       # Load mem_array into ymm2
    vpermi2w  %ymm2, %ymm0, %ymm1 # Perform vpermi2w
    vmovdqu   %ymm1, (%r8)        # Store the result into result_array
    ret

    .globl vpermi2w_func_mem
    .type vpermi2w_func_mem, @function
vpermi2w_func_mem:
    # Input arguments:
    # rdi: data_array (pointer to unsigned short[16])
    # rsi: index_array (pointer to unsigned short[16])
    # rdx: mem_array (pointer to unsigned short[16])
    # rcx: mask_value (unsigned int)
    # r8:  result_array (pointer to unsigned short[16])

    kmovd     %ecx, %k0           # Load mask into k0 register
    vmovdqu   (%rdi), %ymm4       # Load data_array into ymm4
    vmovdqu   (%rsi), %ymm3       # Load index_array into ymm3
    vpermi2w  (%rdx), %ymm4, %ymm3 # Perform vpermi2w with memory operand and mask
    vmovdqu   %ymm3, (%r8)        # Store the result into result_array
    ret
