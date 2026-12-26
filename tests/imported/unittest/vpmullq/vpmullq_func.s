# File: vpmullq_func.s

    .globl vpmullq_func
    .type vpmullq_func, @function
vpmullq_func:
    # Input arguments:
    # rdi: input1 (pointer to uint64_t[4] - first input array)
    # rsi: input2 (pointer to uint64_t[4] - second input array)  
    # rdx: result (pointer to uint64_t[4] - output array)

    # Load input arrays into ymm registers
    vmovdqu64   (%rdi), %ymm22       # Load input1 into ymm0
    vmovdqu64   (%rsi), %ymm23     # Load input2 into ymm1

    vmovdqu64   %ymm23, %ymm1
    
    # Perform vpmullq without masking (uses k0 implicitly)
    # vpmullq performs packed multiplication of 64-bit integers
    # This will multiply corresponding elements from ymm1 and ymm0,
    # storing results in ymm2
    vpmullq   %ymm22, %ymm23, %ymm20
        
    # Store result back to memory
    vmovdqu64   %ymm20, (%rdx)       # Store result to output array
    
    ret 
 