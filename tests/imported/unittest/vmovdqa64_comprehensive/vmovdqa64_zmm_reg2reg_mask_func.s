.globl vmovdqa64_zmm_reg2reg_mask_func
.type vmovdqa64_zmm_reg2reg_mask_func, @function

# vmovdqa64_zmm_reg2reg_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask)
# %rdi = src pointer, %rsi = dst pointer, %rdx = mask value
vmovdqa64_zmm_reg2reg_mask_func:
    # Load mask into k1 register
    kmovb %edx, %k1
    
    # Load source data into zmm0
    vmovdqu64 (%rdi), %zmm0
    
    # Load destination data into zmm1
    vmovdqu64 (%rsi), %zmm1
    
    # Perform masked move: vmovdqa64 with k1 mask
    vmovdqa64 %zmm0, %zmm1{%k1}
    
    # Store result back to destination
    vmovdqu64 %zmm1, (%rsi)
    
    ret
