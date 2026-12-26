.globl vmovdqa64_xmm_mem2reg_mask_func
.type vmovdqa64_xmm_mem2reg_mask_func, @function

# vmovdqa64_xmm_mem2reg_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask)
# %rdi = src pointer, %rsi = dst pointer, %rdx = mask value
vmovdqa64_xmm_mem2reg_mask_func:
    # Load mask into k1 register
    kmovb %edx, %k1
    
    # Load destination data into xmm1 (to preserve unmasked elements)
    vmovdqu64 (%rsi), %xmm1
    
    # Perform masked load: vmovdqa64 memory to register with k1 mask
    vmovdqa64 (%rdi), %xmm1{%k1}
    
    # Store result back to destination
    vmovdqu64 %xmm1, (%rsi)
    
    ret
