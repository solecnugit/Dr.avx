# File: vmovdqu64_func.s

    .globl vmovdqu64_func
    .type vmovdqu64_func, @function
vmovdqu64_func:
    # Input arguments:
    # rdi: source_array (pointer to uint64_t[4] - source data)
    # rsi: dest_array (pointer to uint64_t[4] - destination array)
    # rdx: mask_value (uint8_t - 4-bit mask for k1)

    # Load source data into ymm1
    vmovdqu   (%rdi), %ymm1       # Load 4 x 64-bit values into ymm1
    
    # Load mask into k1
    kmovw     %edx, %k1           # Load 4-bit mask into k1
    
    # Perform vmovdqu64 with mask {%k1}
    vmovdqu64 %ymm1, (%rsi){%k1}  # Store ymm1 to dest_array with mask k1
    
    ret
