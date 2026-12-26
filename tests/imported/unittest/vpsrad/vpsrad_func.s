# File: vpsrad_func.s

    .globl vpsrad_func
    .type vpsrad_func, @function
vpsrad_func:
    # Input arguments:
    # rdi: data_array (pointer to int32_t[8])
    # rsi: result_array (pointer to int32_t[8])
    # Note: shift count is fixed to 3 in this implementation

    vmovdqu (%rdi), %ymm0      # Load data_array into ymm0
    
    # vpsrad performs shift right arithmetic on 32-bit integers with immediate shift count
    vpsrad    $3, %ymm0, %ymm1   # Perform vpsrad with immediate shift count 3
    
    vmovdqu %ymm1, (%rsi)       # Store the result into result_array
    ret 