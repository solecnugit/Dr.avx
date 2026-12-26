# File: vpgatherdd_func.s

    .globl vpgatherdd_func
    .type vpgatherdd_func, @function
vpgatherdd_func:
    # Input arguments:
    # rdi: base_array (pointer to uint32_t array - base address for gather)
    # rsi: index_array (pointer to uint32_t[8] - indices for gather)
    # rdx: mask_value (uint8_t - 8-bit mask for k5)
    # rcx: result_array (pointer to uint32_t[8] - output array)

    # Load indices into ymm1
    vmovdqu   (%rsi), %ymm1       # Load 8 x 32-bit indices into ymm1
    
    # Load mask into k5
    kmovb     %edx, %k5           # Load 8-bit mask into k5
    
    # Initialize destination register to zero (required for gather operations)
    vpxord    %ymm3, %ymm3, %ymm3  # Clear ymm3
    
    # Perform vpgatherdd - gather 8 x 32-bit values
    # vpgatherdd {%k5} (%rcx,%ymm1,4)[4byte] -> %ymm3 %k5
    vpgatherdd (%rdi,%ymm1,4), %ymm3{%k5}
    
    # Store result
    vmovdqu   %ymm3, (%rcx)       # Store result to result_array
    
    ret
    