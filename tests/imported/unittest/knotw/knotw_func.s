# File: knotw_func.s

    .globl knotw_func
    .type knotw_func, @function
knotw_func:
    # Input arguments:
    # rdi: input_mask (uint16_t - input 16-bit mask)
    # rsi: result_ptr (pointer to uint16_t - output result)

    # Load input mask into k1
    kmovw    %edi, %k1           # Load input_mask into k1

    # Perform knotw k1 -> k2 (bitwise NOT: ~k1)
    knotw    %k1, %k2            # k2 = ~k1

    # Store result
    kmovw    %k2, %eax           # Move result to eax
    movw     %ax, (%rsi)         # Store result to memory

    ret
