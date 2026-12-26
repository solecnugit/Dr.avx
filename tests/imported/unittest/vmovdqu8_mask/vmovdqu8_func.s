# File: vmovdqu8_func.s

    .globl vmovdqu8_func_xmm
    .type vmovdqu8_func_xmm, @function
vmovdqu8_func_xmm:
    # Input arguments:
    # rdi: source_array (pointer to uint8_t[16] - source data)
    # rsi: dest_array (pointer to uint8_t[16] - destination array)
    # rdx: mask_value (uint16_t - 16-bit mask for k1)

    # Load source data into xmm1
    vmovdqu   (%rdi), %xmm1       # Load 16 x 8-bit values into xmm1
    
    # Load destination data into xmm2 (for register-to-register test)
    vmovdqu   (%rsi), %xmm2       # Load current dest_array values
    
    # Load mask into k1
    kmovw     %edx, %k1           # Load 16-bit mask into k1
    
    # Perform vmovdqu8 register-to-register with mask {%k1}
    vmovdqu8  %xmm1, %xmm2{%k1}   # Move xmm1 to xmm2 with mask k1
    
    # Store the result back to memory
    vmovdqu   %xmm2, (%rsi)       # Store xmm2 to dest_array
    
    ret

    .globl vmovdqu8_func_ymm
    .type vmovdqu8_func_ymm, @function
vmovdqu8_func_ymm:
    # Input arguments:
    # rdi: source_array (pointer to uint8_t[32] - source data)
    # rsi: dest_array (pointer to uint8_t[32] - destination array)
    # rdx: mask_value (uint32_t - 32-bit mask for k1)

    # Load source data into ymm1
    vmovdqu   (%rdi), %ymm1       # Load 32 x 8-bit values into ymm1
    
    # Load destination data into ymm2 (for register-to-register test)
    vmovdqu   (%rsi), %ymm2       # Load current dest_array values
    
    # Load mask into k1
    kmovd     %edx, %k1           # Load 32-bit mask into k1
    
    # Perform vmovdqu8 register-to-register with mask {%k1}
    vmovdqu8  %ymm1, %ymm2{%k1}   # Move ymm1 to ymm2 with mask k1
    
    # Store the result back to memory
    vmovdqu   %ymm2, (%rsi)       # Store ymm2 to dest_array
    
    ret
