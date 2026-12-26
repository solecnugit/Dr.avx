# File: vprorq_func.s

    .globl vprorq_func
    .type vprorq_func, @function
vprorq_func:
    # Input arguments:
    # rdi: data_array (pointer to uint64_t[2])
    # rsi: result_array (pointer to uint64_t[2])
    # Note: shift count is fixed to 3 in this implementation

    vmovdqu (%rdi), %xmm0      # Load data_array into xmm0
    
    # vprorq performs rotate right on 64-bit elements with immediate shift count
    vprorq    $3, %xmm0, %xmm1   # Perform vprorq with immediate shift count 3
    
    vmovdqu64 %xmm1, (%rsi)       # Store the result into result_array
    ret
