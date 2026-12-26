# File: vpsrad_merge_func.s

    .globl vpsrad_merge_func
    .type vpsrad_merge_func, @function
vpsrad_merge_func:
    # Input arguments:
    # rdi: data_array (pointer to int32_t[8])
    # rsi: result_array (pointer to int32_t[8])
    # rdx: merge_array (pointer to int32_t[8])
    # rcx: mask_value (uint8_t)

    vmovdqu (%rdi), %ymm0      # Load data_array into ymm0
    vmovdqu (%rdx), %ymm2      # Load merge_array into ymm2
    kmovb  %ecx, %k1          # Load mask value into k1 register
    
    # vpsrad with mask and merge
    vpsrad $3, %ymm0, %ymm2{%k1}   # Shift right arithmetic with mask, merge with ymm2
    
    vmovdqu %ymm2, (%rsi)      # Store the result into result_array
    ret

    .globl vpsrad_zero_mask_func
    .type vpsrad_zero_mask_func, @function
vpsrad_zero_mask_func:
    # Input arguments:
    # rdi: data_array (pointer to int32_t[8])
    # rsi: result_array (pointer to int32_t[8])
    # rdx: mask_value (uint8_t)

    vmovdqu (%rdi), %ymm0      # Load data_array into ymm0
    kmovb  %edx, %k1          # Load mask value into k1 register
    
    # vpsrad with mask and zero
    vpsrad $3, %ymm0, %ymm1{%k1}{z}   # Shift right arithmetic with mask, zero-masking
    
    vmovdqu %ymm1, (%rsi)      # Store the result into result_array
    ret 