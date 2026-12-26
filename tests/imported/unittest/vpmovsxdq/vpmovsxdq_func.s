# File: vpmovsxdq_func.s

    .globl vpmovsxdq_func
    .type vpmovsxdq_func, @function
vpmovsxdq_func:
    # Input arguments:
    # rdi: source_array (pointer to uint32_t[2] - source data, 8 bytes used)
    # rsi: dest_array (pointer to uint64_t[2] - destination array)
    # rdx: mask_value (uint8_t) - not used; k0 means no masking

    # Perform sign-extend move from memory [rdi] (8 bytes -> 2x dwords) to xmm26
    # Using no writemask is equivalent to {k0}
    vmovdqu64 (%rdi), %xmm26

    vpmovsxdq %xmm26, %ymm10

    # Store the 2x 64-bit results to destination
    vmovdqu64 %ymm10, (%rsi)

    ret 
    

