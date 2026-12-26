.text
.globl vpextrq_func
.type vpextrq_func, @function
vpextrq_func:
    # rdi = src (uint64_t[2])
    # rsi = dest base (uint64_t[9])

    vmovdqu64   (%rdi), %xmm29       # Load src into XMM29
    mov         %rsi, %r8            # r8 = dest base pointer
    vpextrq     $0x01, %xmm29, 0x40(%r8)  # Store element 1 to dest[8]
    ret

.size vpextrq_func, .-vpextrq_func 