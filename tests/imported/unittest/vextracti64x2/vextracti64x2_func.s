.text
.globl vextracti64x2_func
.type vextracti64x2_func, @function
vextracti64x2_func:
    # rdi = src (uint64_t[4])
    # rsi = dest base (uint64_t[2])

    vmovdqu64   (%rdi), %ymm26
    vextracti64x2 $0x01, %ymm26, %xmm26
    vmovdqu64   %xmm26, (%rsi)
    ret

.size vextracti64x2_func, .-vextracti64x2_func 