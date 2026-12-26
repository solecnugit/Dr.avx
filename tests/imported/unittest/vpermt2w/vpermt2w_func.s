# File: vpermt2w_func.s

    .globl vpermt2w_func
    .type vpermt2w_func, @function
vpermt2w_func:
    # Input arguments:
    # rdi: data_array (pointer to unsigned char[32])
    # rsi: index_array (pointer to unsigned char[32])
    # rdx: mem_array (pointer to unsigned char[32])
    # rcx: mask_value (unsigned int)
    # r8:  result_array (pointer to unsigned char[32])

    vmovdqu   (%rdi), %ymm0       # Load data_array into ymm0
    vmovdqu   (%rsi), %ymm3       # Load index_array into ymm3
    vmovdqu   (%rdx), %ymm4       # Load mem_array into ymm4
    # kmovw       %ecx, %k1           # Load mask_value into k1, now don't use
    vpermt2w  %ymm4, %ymm3, %ymm0 # Perform vpermt2w
    vmovdqu   %ymm0, (%r8)        # Store the result into result_array
    ret
