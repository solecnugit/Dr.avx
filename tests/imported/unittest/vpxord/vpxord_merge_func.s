# File: vpxord_merge_func.s

    .globl vpxord_merge_func
    .type vpxord_merge_func, @function
vpxord_merge_func:
    # Input arguments:
    # rdi: data_array (pointer to uint32_t[4])
    # rsi: result_array (pointer to uint32_t[4])  
    # rdx: merge_array (pointer to uint32_t[4])
    # rcx: mask_value (uint8_t)
    # This function performs vpxord {%k0} %xmm29, %xmm29, %xmm29 with merge masking

    # Load mask into k0 register
    kmovb %ecx, %k0
    
    # Load data into xmm29
    vmovdqu (%rdi), %xmm29
    
    # Load merge data into xmm30 (this acts as the destination before masking)
    vmovdqu (%rdx), %xmm30
    
    # Copy merge data to result register first
    vmovdqu %xmm30, %xmm31
    
    # Perform vpxord with merge masking
    # {%k0} means merge masking: if mask bit = 1, perform operation; if mask bit = 0, keep original
    vpxord %xmm29, %xmm29, %xmm31{%k0}   # %xmm31 = merge masked XOR result
    
    # Store result
    vmovdqu %xmm31, (%rsi)
    ret

    .globl vpxord_zero_mask_func  
    .type vpxord_zero_mask_func, @function
vpxord_zero_mask_func:
    # Input arguments:
    # rdi: data_array (pointer to uint32_t[4])
    # rsi: result_array (pointer to uint32_t[4])
    # rdx: mask_value (uint8_t)
    # This function performs vpxord {%k0}{z} %xmm29, %xmm29, %xmm29 with zero masking

    # Load mask into k0 register
    kmovb %edx, %k0
    
    # Load data into xmm29
    vmovdqu (%rdi), %xmm29
    
    # Perform vpxord with zero masking  
    # {%k0}{z} means zero masking: if mask bit = 1, perform operation; if mask bit = 0, zero out
    vpxord %xmm29, %xmm29, %xmm30{%k0}{z}   # %xmm30 = zero masked XOR result
    
    # Store result
    vmovdqu %xmm30, (%rsi)
    ret 