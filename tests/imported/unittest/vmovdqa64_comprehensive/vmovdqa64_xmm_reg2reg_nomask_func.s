.globl vmovdqa64_xmm_reg2reg_nomask_func
.type vmovdqa64_xmm_reg2reg_nomask_func, @function

# vmovdqa64_xmm_reg2reg_nomask_func(uint64_t *src, uint64_t *dst)
# %rdi = src pointer, %rsi = dst pointer
vmovdqa64_xmm_reg2reg_nomask_func:
    # Load source data into xmm0
    vmovdqu64 (%rdi), %xmm0
    
    # Perform move without mask: vmovdqa64 (all elements copied)
    vmovdqa64 %xmm0, %xmm1
    
    # Store result to destination
    vmovdqu64 %xmm1, (%rsi)
    
    ret
