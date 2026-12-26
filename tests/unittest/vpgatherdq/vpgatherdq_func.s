.text
.macro gather name,op,index,dst,full,scale
.globl \name
.type \name, @function
\name:
    vmovdqu64 (%rsi), %zmm10
    vmovdqu64 (%rsi), %zmm20
    vmovdqu64 (%rcx), %\full
    kmovw %edx, %k4
    mov %rdi, -8(%rsp)
    \op \scale(%rdi,%\index,\scale), %\dst{%k4}
    vmovdqu64 %\full, (%rcx)
    kmovw %k4, %eax
    cmp %rdi, -8(%rsp)
    je 1f
    mov $-1, %eax
1:  ret
.endm
.macro cases name,op,scale
    gather \name\()2, \op, xmm20, xmm17, zmm17, \scale
    gather \name\()4, \op, ymm10, ymm11, zmm11, \scale
    gather \name\()8, \op, zmm20, zmm17, zmm17, \scale
.endm
gather dq2, vpgatherdq, xmm20, xmm17, zmm17, 8
gather dq4, vpgatherdq, xmm10, ymm11, zmm11, 8
gather dq8, vpgatherdq, ymm20, zmm17, zmm17, 8
gather dp2, vgatherdpd, xmm10, xmm11, zmm11, 8
gather dp4, vgatherdpd, xmm20, ymm17, zmm17, 8
gather dp8, vgatherdpd, ymm10, zmm11, zmm11, 8
cases qq, vpgatherqq, 8
cases qp, vgatherqpd, 8
cases dd, vpgatherdd, 4
cases ps, vgatherdps, 4
.section .note.GNU-stack,"",@progbits
