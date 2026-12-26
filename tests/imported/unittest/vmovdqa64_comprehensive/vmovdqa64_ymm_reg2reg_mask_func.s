.globl vmovdqa64_ymm_reg2reg_mask_func
.type vmovdqa64_ymm_reg2reg_mask_func, @function

# vmovdqa64_ymm_reg2reg_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask)
# %rdi = src pointer, %rsi = dst pointer, %rdx = mask value
vmovdqa64_ymm_reg2reg_mask_func:
    # Load mask into k1 register
    kmovb %edx, %k1
    
    # Load source data into ymm0
    vmovdqu64 (%rdi), %ymm30
    
    # Load destination data into ymm1
    vmovdqu64 (%rsi), %ymm1
    
    # Perform masked move: vmovdqa64 with k1 mask
    vmovdqa64 %ymm30, %ymm1{%k1}
    
    # Store result back to destination
    vmovdqu64 %ymm1, (%rsi)
    
    ret
