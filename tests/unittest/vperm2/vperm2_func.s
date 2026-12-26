.text
.macro perm it,tt,vl,n
    vmovdqu64 (%rdi), %zmm13
    vmovdqu64 64(%rdi), %zmm21
    vmovdqu64 (%rdx), %zmm31
    \it %\vl\()21, %\vl\()13, %\vl\()31{%k2}
    vmovdqu64 %zmm31, (%rsi)
    vmovdqu64 (%rdx), %zmm10
    \tt 64(%rdi), %\vl\()10, %\vl\()13{%k2}{z}
    vmovdqu64 %zmm13, 64(%rsi)
    vmovdqu64 (%rdi), %zmm30
    \tt 64(%rdi){1to\n}, %\vl\()10, %\vl\()30
    vmovdqu64 %zmm30, 128(%rsi)
    vmovdqu64 (%rdx), %zmm11
    \it %\vl\()11, %\vl\()21, %\vl\()11
    vmovdqu64 %zmm11, 192(%rsi)
    add $256, %rsi
.endm
.globl perm2
.type perm2, @function
perm2:
    mov %rdi, -96(%rsp)
    kmovw %ecx, %k2
    perm vpermi2d, vpermt2d, xmm, 4
    perm vpermi2d, vpermt2d, ymm, 8
    perm vpermi2d, vpermt2d, zmm, 16
    perm vpermi2ps, vpermt2ps, xmm, 4
    perm vpermi2ps, vpermt2ps, ymm, 8
    perm vpermi2ps, vpermt2ps, zmm, 16
    add $64, %rdx
    perm vpermi2q, vpermt2q, xmm, 2
    perm vpermi2q, vpermt2q, ymm, 4
    perm vpermi2q, vpermt2q, zmm, 8
    perm vpermi2pd, vpermt2pd, xmm, 2
    perm vpermi2pd, vpermt2pd, ymm, 4
    perm vpermi2pd, vpermt2pd, zmm, 8
    vmovdqu64 (%rdi), %zmm15
    vmovdqu64 (%rdx), %zmm14
    vpermt2q 64(%rdi), %ymm14, %ymm15
    vmovdqu64 %zmm15, (%rsi)
    xor %eax, %eax
    cmp %rdi, -96(%rsp)
    setne %al
    ret

.macro record
    vmovdqu64 %zmm25, (%rsi)
    add $64, %rsi
    vmovdqu64 (%rdi), %zmm25
.endm
.globl perm1
.type perm1, @function
perm1:
    kmovw %ecx, %k3
    vmovdqu64 (%rdi), %zmm25
    vmovdqu64 (%rdx), %zmm27
    vpermps %zmm25, %zmm27, %zmm25{%k3}
    record
    vpermd (%rdi), %ymm27, %ymm25{%k3}{z}
    record
    vmovdqu64 64(%rdx), %zmm27
    vpermq %zmm25, %zmm27, %zmm25{%k3}
    record
    vpermpd (%rdi), %ymm27, %ymm25{%k3}{z}
    record
    vpermpd $0x9c, %zmm25, %zmm25{%k3}
    record
    vpermq $0x9c, (%rdi), %ymm25{%k3}{z}
    record
    vpermq (%rdi){1to8}, %zmm27, %zmm25{%k3}
    record
    lea 64(%rdi), %rax
    vpermpd $0x9c, -64(%rax){1to4}, %ymm25{%k3}{z}
    record
    ret
.section .note.GNU-stack,"",@progbits
