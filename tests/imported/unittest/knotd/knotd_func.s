# File: knotd_func.s

    .globl knotd_func
    .type knotd_func, @function
knotd_func:
    # Input arguments:
    # rdi: input_mask (uint32_t - input 32-bit mask)
    # rsi: result_ptr (pointer to uint32_t - output result)

    # Load input mask into k1
    kmovd    %edi, %k1           # Load input_mask into k1

    # Perform knotd k1 -> k2 (bitwise NOT: ~k1)
    knotd    %k1, %k2            # k2 = ~k1

    # Store result
    kmovd    %k2, %eax           # Move result to eax
    movl     %eax, (%rsi)        # Store result to memory

    ret
