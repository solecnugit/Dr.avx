# File: vpermt2d_func.s
# This implements vpermt2d instruction to permute 32-bit integers from two source vectors
# based on indices in a control vector

    .globl vpermt2d_func
    .type vpermt2d_func, @function
vpermt2d_func:
    # Input arguments:
    # rdi: data_array (pointer to unsigned int[8])  - First source vector
    # rsi: index_array (pointer to unsigned int[8]) - Control vector with indices
    # rdx: mem_array (pointer to unsigned int[8])   - Second source vector 
    # rcx: mask_value (int)                         - k1 mask register value
    # r8:  result_array (pointer to unsigned int[8])- Output vector

    vmovdqu32 (%rdi), %ymm0       # Load data_array into ymm0
    vmovdqu32 (%rsi), %ymm3       # Load index_array into ymm3  
    vmovdqu32 (%rdx), %ymm4       # Load mem_array into ymm4
    # kmovw     %ecx, %k1           # Load mask_value into k1 register
    vpermt2d  %ymm4, %ymm3, %ymm0 # Permute 32-bit integers using indices
    vmovdqu32 %ymm0, (%r8)        # Store result into result_array
    ret
