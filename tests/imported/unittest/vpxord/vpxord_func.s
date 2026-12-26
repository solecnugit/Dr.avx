# File: vpxord_func.s

    .globl vpxord_func
    .type vpxord_func, @function
vpxord_func:
    # Input arguments:
    # rdi: data_array (pointer to uint32_t[4])
    # rsi: result_array (pointer to uint32_t[4])
    # This function performs vpxord %xmm29, %xmm29, %xmm29 (XOR with itself)

    vmovdqu64 (%rdi), %xmm29     # Load data_array into xmm29
    
    # vpxord performs XOR on packed 32-bit elements
    # XORing %xmm29 with itself should result in all zeros
    vpxord    %xmm29, %xmm29, %xmm29   # Perform vpxord: %xmm29 = %xmm29 ^ %xmm29
    
    vmovdqu64 %xmm29, (%rsi)     # Store the result into result_array
    ret 
    