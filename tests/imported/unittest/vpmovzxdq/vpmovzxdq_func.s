# File: vpmovzxdq_func.s

    .globl vpmovzxdq_func
    .type vpmovzxdq_func, @function
vpmovzxdq_func:
    # Input arguments:
    # rdi: source_array (pointer to uint32_t[4] - source data)
    # rsi: dest_array (pointer to uint64_t[4] - destination array)
    # rdx: mask_value (uint8_t - 4-bit mask for k1)

    # Load mask into k1 (only lower 4 bits are used)
    kmovb    %edx, %k1           # Load mask into k1

    # Load source data (128-bit) into xmm4
    vmovdqu32 (%rdi), %xmm4      # Load 4 x 32-bit values into xmm4

    # To preserve masked-off destination elements, first load the current
    # destination contents into the destination register (merge-masking preserves
    # these lanes in the register), then perform the masked operation, and write back.
    vmovdqu64 (%rsi), %ymm22     # Load current dest into ymm22
    vpmovzxdq %xmm4, %ymm22{%k1} # Zero-extend into ymm22 for lanes enabled by k1
    vmovdqu64 %ymm22, (%rsi)     # Store full register; masked-off lanes preserved

    ret 
    