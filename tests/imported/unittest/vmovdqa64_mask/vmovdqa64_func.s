# File: vmovdqa64_func.s

    .globl vmovdqu64_func
    .type vmovdqu64_func, @function
vmovdqu64_func:
    # Input arguments:
    # rdi: source_array (pointer to uint64_t[4] - source data)
    # rsi: dest_array (pointer to uint64_t[4] - destination array)
    # rdx: mask_value (uint8_t - 4-bit mask for k1)

    # Load mask into k1 (only lower 4 bits are used)
    kmovb    %edx, %k1           # Load mask into k1

    # Load source data into ymm1 (without masking)
    vmovdqa64 (%rdi), %ymm1      # Load 4 x 64-bit values into ymm1

    
    # Perform vmovdqa64 with mask {%k1} during store
    vmovdqa64 %ymm1, (%rsi){%k1} # Store ymm1 to dest_array with mask k1
    
    ret 
