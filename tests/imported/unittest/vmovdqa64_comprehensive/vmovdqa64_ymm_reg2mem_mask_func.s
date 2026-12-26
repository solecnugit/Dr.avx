.globl vmovdqa64_ymm_reg2mem_mask_func
.type vmovdqa64_ymm_reg2mem_mask_func, @function

# vmovdqa64_ymm_reg2mem_mask_func(uint64_t *src, uint64_t *dst, uint8_t mask)
# %rdi = src pointer, %rsi = dst pointer, %rdx = mask value
vmovdqa64_ymm_reg2mem_mask_func:
    # Load mask into k1 register
    kmovb %edx, %k1
    
    # Load source data into ymm0
    vmovdqu64 (%rdi), %ymm0
    
    # Perform masked store: vmovdqa64 register to memory with k1 mask
    vmovdqa64 %ymm0, (%rsi){%k1}
    
    ret
