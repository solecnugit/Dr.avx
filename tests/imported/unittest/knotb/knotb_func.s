# File: knotb_func.s

    .globl knotb_func
    .type knotb_func, @function
knotb_func:
    # Input arguments:
    # rdi: input_mask (uint8_t - input 8-bit mask)
    # rsi: result_ptr (pointer to uint8_t - output result)

    # Load input mask into k1
    kmovb    %edi, %k1           # Load input_mask into k1

    # Perform knotb k1 -> k2 (bitwise NOT: ~k1)
    knotb    %k1, %k2            # k2 = ~k1

    # Store result
    kmovb    %k2, %eax           # Move result to eax
    movb     %al, (%rsi)         # Store result to memory

    ret
