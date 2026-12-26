# File: vpgatherdq_func.s

    .globl vpgatherdq_func
    .type vpgatherdq_func, @function
vpgatherdq_func:
    # Input arguments:
    # rdi: base_array (pointer to uint32_t array - base address for gather)
    # rsi: index_array (pointer to uint32_t[8] - indices for gather)
    # rdx: mask_value (uint8_t - 8-bit mask for k5)
    # rcx: result_array (pointer to uint32_t[8] - output array)

    # Load indices into ymm1
    vmovdqu   (%rsi), %xmm1       # Load 4 x 32-bit indices into xmm1 (only need 4 indices for vpgatherdq)
    
    # Load mask into k3
    kmovb     %edx, %k3           # Load 8-bit mask into k3
    
    # Initialize destination register to zero (required for gather operations)
    vpxord    %ymm0, %ymm0, %ymm0  # Clear ymm0
    
    # Perform vpgatherdq - gather 4 x 64-bit values
    vpgatherdq (%rdi,%xmm1,8), %ymm0{%k3}
    
    # Store result
    vmovdqu   %ymm0, (%rcx)       # Store result to result_array
    
    ret
    