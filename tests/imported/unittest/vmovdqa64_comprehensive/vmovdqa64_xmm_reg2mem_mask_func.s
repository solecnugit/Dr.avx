.globl vmovdqa64_xmm_reg2mem_mask_func
.type vmovdqa64_xmm_reg2mem_mask_func, @function

# vmovdqa64_xmm_reg2mem_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask)
# %rdi = src pointer, %rsi = dst pointer, %rdx = mask value
vmovdqa64_xmm_reg2mem_mask_func:
    # Load mask into k1 register
    kmovb %edx, %k1
    
    # Load source data into xmm0
    vmovdqu64 (%rdi), %xmm0
    
    # Perform masked store: vmovdqa64 register to memory with k1 mask
    vmovdqa64 %xmm0, (%rsi){%k1}
    
    ret
