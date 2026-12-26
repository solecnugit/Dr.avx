# File: knotq_func.s

    .globl knotq_func
    .type knotq_func, @function
knotq_func:
    # Input arguments:
    # rdi: input_mask (uint64_t - input 64-bit mask)
    # rsi: result_ptr (pointer to uint64_t - output result)

    # Load input mask into k1
    kmovq    %rdi, %k1           # Load input_mask into k1

    # Perform knotq k1 -> k2 (bitwise NOT: ~k1)
    knotq    %k1, %k2            # k2 = ~k1

    # Store result
    kmovq    %k2, %rax           # Move result to rax
    movq     %rax, (%rsi)        # Store result to memory

    ret
