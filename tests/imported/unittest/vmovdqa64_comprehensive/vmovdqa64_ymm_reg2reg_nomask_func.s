.globl vmovdqa64_ymm_reg2reg_nomask_func
.type vmovdqa64_ymm_reg2reg_nomask_func, @function

# vmovdqa64_ymm_reg2reg_nomask_func(uint64_t *src, uint64_t *dst)
# %rdi = src pointer, %rsi = dst pointer
vmovdqa64_ymm_reg2reg_nomask_func:
    # Load source data into ymm0
    vmovdqu64 (%rdi), %ymm0
    
    # Perform move without mask: vmovdqa64 (all elements copied)
    vmovdqa64 %ymm0, %ymm30
   
    vmovdqa64 %ymm30, %ymm29

    vmovdqa64 %ymm29, %ymm1
    
    # Store result to destination
    vmovdqu64 %ymm1, (%rsi)
    
    ret
