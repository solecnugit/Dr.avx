# File: vpermt2w_mem.s

    .globl vpermt2w_mem_func
    .type vpermt2w_mem_func, @function
vpermt2w_mem_func:
    # Input arguments:
    # rdi: data_array (pointer to unsigned short[16])
    # rsi: index_array (pointer to unsigned short[16])
    # rdx: mem_base (will be used as r12)
    # rcx: mem_index (will be used as rax)
    # r8:  mask_value (unsigned int)
    # r9:  result_array (pointer to unsigned short[16])

    # Setup registers for the test
    vmovdqu   (%rdi), %ymm0       # Load data_array into ymm0
    vmovdqu   (%rsi), %ymm1       # Load index_array into ymm1
    mov       %rdx, %r12          # Set r12 to mem_base
    mov       %rcx, %rax          # Set rax to mem_index

    # Execute the vpermt2w instruction with the specific addressing pattern
    vpermt2w  0x20(%r12,%rax,2), %ymm1, %ymm0   # Perform vpermt2w using memory operand

    # Store the result
    vmovdqu   %ymm0, (%r9)        # Store the result into result_array
    ret 