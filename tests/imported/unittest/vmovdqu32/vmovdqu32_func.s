# File: vmovdqu32_func.s

    .globl vmovdqu32_func
    .type vmovdqu32_func, @function
vmovdqu32_func:
    # Input arguments:
    # rdi: source_array (pointer to uint32_t[8] - source data)
    # rsi: dest_array (pointer to uint32_t[8] - destination array)
    # rdx: mask_value (uint8_t - 8-bit mask for k1)

    # Load mask into k1 (only lower 8 bits are used for ymm)
    kmovb    %edx, %k1           # Load mask into k1

    # Load source data into ymm0 (without masking)
    vmovdqu32 (%rdi), %ymm0      # Load 8 x 32-bit values into ymm0

    # Load current destination data into ymm2 first
    vmovdqu32 (%rsi), %ymm2      # Load current destination values into ymm2

    # Perform vmovdqu32 with mask {%k1} ymm0 -> ymm2 (merging masked move)
    vmovdqu32 %ymm0, %ymm2{%k1}  # Move ymm0 to ymm2 with mask k1 (preserves unmasked elements)

    # Store result back to destination
    vmovdqu32 %ymm2, (%rsi)      # Store ymm2 to dest_array
    
    ret
