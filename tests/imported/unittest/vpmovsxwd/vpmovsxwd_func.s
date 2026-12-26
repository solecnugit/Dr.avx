# File: vpmovsxwd_func.s

    .globl vpmovsxwd_func
    .type vpmovsxwd_func, @function
vpmovsxwd_func:
    # Input arguments:
    # rdi: source_array (pointer to uint16_t[4] - 8 bytes used)
    # rsi: dest_array (pointer to uint32_t[4] - destination array)
    # rdx: mask_value (uint8_t) - unused (no mask register)

    # Load source 8 bytes (4x16) into xmm4
    vmovq    (%rdi), %xmm4

    # Sign-extend 4x16 -> 4x32 into XMM register (no masking)
    vpmovsxwd %xmm4, %xmm26
    # Store 16 bytes (4 x 32-bit)
    vmovdqu32 %xmm26, (%rsi)

    ret
    

