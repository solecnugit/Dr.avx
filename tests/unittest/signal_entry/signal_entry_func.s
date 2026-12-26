    .text
    /* void read_state(void *out), out 64-byte aligned:
     *   0 ZMM1, 64 ZMM2, 128 ZMM17, 192 YMM3, 224 YMM4, 256 K1, 320 FXSAVE. */
    .globl read_state
    .type read_state, @function
read_state:
    vmovdqu64 %zmm1, (%rdi)
    vmovdqu64 %zmm2, 64(%rdi)
    vmovdqu64 %zmm17, 128(%rdi)
    vmovdqu %ymm3, 192(%rdi)
    vmovdqu %ymm4, 224(%rdi)
    kmovq %k1, 256(%rdi)
    fxsave64 320(%rdi)
    ret

    /* void set_state(const void *pattern, uint32_t mxcsr, uint32_t fcw):
     * ZMM1, ZMM17, YMM3 and K1 from the pattern; ZMM2 and YMM4 too, with
     * VEX zeroing bits above 255 and 127; MXCSR; and one 1.0 on the x87
     * stack under the given control word. */
    .globl set_state
    .type set_state, @function
set_state:
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rdi), %zmm17
    vmovdqu64 (%rdi), %zmm2
    vmovdqu (%rdi), %ymm2
    vmovdqu64 (%rdi), %zmm3
    vmovdqu (%rdi), %ymm3
    vmovdqu64 (%rdi), %zmm4
    vmovdqu (%rdi), %xmm4
    kmovq (%rdi), %k1
    push %rsi
    ldmxcsr (%rsp)
    mov %edx, (%rsp)
    fninit
    fldcw (%rsp)
    fld1
    pop %rsi
    ret

    /* void trap(void): raises SIGILL; the handler skips the 2-byte UD2. */
    .globl trap
    .type trap, @function
trap:
    ud2
    ret

    /* void trap_with_state(const void *pattern, uint32_t mxcsr, uint32_t fcw,
     *                      void *before, void *after):
     * set_state, read it, trap, and read it again with no code in between. */
    .globl trap_with_state
    .type trap_with_state, @function
trap_with_state:
    push %r8
    push %rcx
    call set_state
    mov (%rsp), %rdi
    call read_state
    ud2
    mov 8(%rsp), %rdi
    call read_state
    pop %rcx
    pop %r8
    /* Leave a clean x87 and MXCSR state for C. */
    fninit
    sub $8, %rsp
    movl $0x1f80, (%rsp)
    ldmxcsr (%rsp)
    add $8, %rsp
    ret

    /* void kill_with_state(const void *pattern, uint32_t mxcsr, uint32_t fcw,
     *                      void *before, void *after, int pid):
     * the same with a kill(pid, SIGUSR1) system call in place of the trap. */
    .globl kill_with_state
    .type kill_with_state, @function
kill_with_state:
    push %r9
    push %r8
    push %rcx
    call set_state
    mov (%rsp), %rdi
    call read_state
    mov $62, %eax
    mov 16(%rsp), %rdi
    mov $10, %esi
    syscall
    mov 8(%rsp), %rdi
    call read_state
    pop %rcx
    pop %r8
    pop %r9
    fninit
    sub $8, %rsp
    movl $0x1f80, (%rsp)
    ldmxcsr (%rsp)
    add $8, %rsp
    ret

    /* void clean_fp(void): x87 and MXCSR back to their initial values. */
    .globl clean_fp
    .type clean_fp, @function
clean_fp:
    fninit
    sub $8, %rsp
    movl $0x1f80, (%rsp)
    ldmxcsr (%rsp)
    add $8, %rsp
    ret

    .section .note.GNU-stack,"",@progbits
