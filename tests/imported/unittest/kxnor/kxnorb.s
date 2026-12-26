# File: kxnorb_func.s

    .globl kxnorb_func
    .type kxnorb_func, @function
kxnorb_func:
    # Input arguments:
    # rdi: mask1 (uint8_t - first 8-bit mask)
    # rsi: mask2 (uint8_t - second 8-bit mask) 
    # rdx: result_ptr (pointer to uint8_t - output result)

    # Load first mask into k1
    kmovb    %edi, %k1           # Load mask1 into k1

    # Load second mask into k2
    kmovb    %esi, %k2           # Load mask2 into k2

    # Perform kxnorb k1, k2 -> k3 (bitwise XNOR: ~(k1 ^ k2))
    kxnorb   %k1, %k2, %k3       # k3 = ~(k1 ^ k2)

    # Store result
    kmovb    %k3, %eax           # Move result to eax
    movb     %al, (%rdx)         # Store result to memory

    ret
