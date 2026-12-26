.text
.macro check vl, w
    # Poison unused bits before extracting the element signs.
    kmovq %rax, %k0
    kmovq %rax, %k7
    vpmov\w\()2m %\vl\()1, %k7
    vpmov\w\()2m %\vl\()31, %k0
    kmovq %k7, (%rdx)
    kmovq %k0, 8(%rdx)
    # k0 is data, not an absent writemask. Check cleared upper lanes.
    kmovq %rsi, %k0
    kmovq %rcx, %k7
    vmovdqu64 %zmm1, %zmm3
    vmovdqu64 %zmm31, %zmm30
    vpmovm2\w %k0, %\vl\()3
    vpmovm2\w %k7, %\vl\()30
    vmovdqu64 %zmm3, 16(%rdx)
    vmovdqu64 %zmm30, 80(%rdx)
    lea 144(%rdx), %rdx
.endm
.globl vpmovmask_func
.type vpmovmask_func, @function
vpmovmask_func:
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 64(%rdi), %zmm31
    mov %rsi, %rcx
    not %rcx
    mov $-1, %rax
    stc
    .irp vl, xmm, ymm, zmm
        check \vl, b
        check \vl, w
        check \vl, d
        check \vl, q
    .endr
    jnc 1f
    cmp $-1, %rax
    setne %al
    movzbl %al, %eax
    ret
1:
    mov $1, %eax
    ret
.section .note.GNU-stack,"",@progbits
