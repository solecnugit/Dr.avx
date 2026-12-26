# File: vpgatherqq_func.s

    .globl vpgatherqq_func
    .type vpgatherqq_func, @function
vpgatherqq_func:
    # Input arguments:
    # rdi: base_array (pointer to uint64_t array - base address for gather)
    # rsi: index_array (pointer to uint32_t[4] - indices for gather)
    # rdx: mask_value (uint8_t - 4-bit mask for k3)
    # rcx: result_array (pointer to uint64_t[4] - output array)

    # Load indices into ymm5 (vpgatherqq uses ymm for indices, not xmm)
    vmovdqu   (%rsi), %ymm5       # Load 4 x 64-bit indices into ymm5
    
    # Load mask into k3
    kmovb     %edx, %k3           # Load 4-bit mask into k3
    
    # Initialize destination register to zero (required for gather operations)
    vpxorq    %ymm1, %ymm1, %ymm1  # Clear ymm1
    
    # Perform vpgatherqq - gather 4 x 64-bit values
    # For vpgatherqq, we need to use ymm register for indices even though only lower part is used
    vpgatherqq (%rdi,%ymm5,8), %ymm1{%k3}
    
    # Store result
    vmovdqu   %ymm1, (%rcx)       # Store result to result_array
    
    ret
