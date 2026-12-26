# File: vmovdqu_func.s

    .globl vmovdqu16_func
    .type vmovdqu16_func, @function
vmovdqu16_func:
    # Input arguments:
    # rdi: source_array (pointer to uint16_t[16] - source data)
    # rsi: dest_array (pointer to uint16_t[16] - destination array)
    # rdx: mask_value (uint16_t - 16-bit mask for k1)

    # Load source data into ymm1
    vmovdqu   (%rdi), %ymm1       # Load 16 x 16-bit values into ymm1
    
    # Load mask into k1
    kmovw     %edx, %k1           # Load 16-bit mask into k1
    
    # Perform vmovdqu16 with mask {%k1}
    vmovdqu16 %ymm1, (%rsi){%k1}  # Store ymm1 to dest_array with mask k1
    
    ret
