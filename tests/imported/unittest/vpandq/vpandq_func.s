.text
.globl vpandq_func
.type vpandq_func, @function
vpandq_func:
    # rdi = input1 (uint64_t[4])
    # rsi = input2 (uint64_t[4])
    # rdx = result (uint64_t[4])

    # Load inputs into YMM registers
    vmovdqu64   (%rdi), %ymm10      # input1 → ymm0
    vmovdqu64   (%rsi), %ymm11      # input2 → ymm1
    pushq %rdi
    pushq %rsi
    pushq %rdx
    pushq %rcx
    pushq %rax

    vmovdqu64 %ymm10, (%rdi)
    vmovdqu64 %ymm11, (%rsi)
    vmovdqu64 (%rdi), %ymm10
    vmovdqu64 (%rsi), %ymm11
    xorq %rcx, %rcx
    vpblendvb %ymm10, %ymm11, %ymm12, %ymm13
    # Perform bitwise AND of 64-bit packed integers
    vpandq      %ymm10, %ymm11, %ymm12  # ymm2 = ymm0 & ymm1

    # Store result back to memory
    vmovdqu64   %ymm12, (%rdx)

    popq %rax
    popq %rcx
    popq %rdx
    popq %rsi
    popq %rdi

    ret

.size vpandq_func, .-vpandq_func 