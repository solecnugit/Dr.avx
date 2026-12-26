# File: vprorq_merge_func.s
# vprorq with merge masking implementation

    .globl vprorq_merge_func
    .type vprorq_merge_func, @function
vprorq_merge_func:
    # Input arguments:
    # rdi: data_array (pointer to uint64_t[2])
    # rsi: result_array (pointer to uint64_t[2])
    # rdx: mask_array (pointer to uint64_t[2] - destination for merge)
    # rcx: mask_value (8-bit mask for k-register)
    # Note: shift count is fixed to 3 in this implementation

    # Load the mask value into k1 register
    kmovb   %ecx, %k1           # Load 8-bit mask into k1 register
    
    # Load data arrays
    vmovdqu (%rdi), %xmm0       # Load source data into xmm0
    vmovdqu (%rdx), %xmm2       # Load merge destination into xmm2
    
    # Perform vprorq with merge masking
    # Only elements where mask bit = 1 will be rotated and stored
    # Elements where mask bit = 0 will keep the original value from xmm2
    vprorq  $3, %xmm0, %xmm2{%k1}  # Merge masked vprorq with shift count 3
    
    # Store the result
    vmovdqu %xmm2, (%rsi)       # Store result to result_array
    ret

    .globl vprorq_zero_mask_func
    .type vprorq_zero_mask_func, @function
vprorq_zero_mask_func:
    # Input arguments:
    # rdi: data_array (pointer to uint64_t[2])
    # rsi: result_array (pointer to uint64_t[2])
    # rdx: mask_value (8-bit mask for k-register)
    # Note: shift count is fixed to 3, uses zero masking

    # Load the mask value into k1 register
    kmovb   %edx, %k1           # Load 8-bit mask into k1 register
    
    # Load data array
    vmovdqu (%rdi), %xmm0       # Load source data into xmm0
    
    # Perform vprorq with zero masking
    # Elements where mask bit = 1 will be rotated
    # Elements where mask bit = 0 will be set to zero
    vprorq  $3, %xmm0, %xmm1{%k1}{z}  # Zero masked vprorq with shift count 3
    
    # Store the result
    vmovdqu %xmm1, (%rsi)       # Store result to result_array
    ret 