.text
.globl vpsrlq_func
.type vpsrlq_func, @function
vpsrlq_func:
    # rdi = src (uint64_t[4])
    # rsi = dest (uint64_t[4])

    vmovdqu64   (%rdi), %ymm30          # Load src into YMM0
    vpsrlq      $0x07, %ymm30, %ymm20   # Logical right shift by 7 bits
    vmovdqu64   %ymm20, (%rsi)         # Store result to dest
    ret

.size vpsrlq_func, .-vpsrlq_func 