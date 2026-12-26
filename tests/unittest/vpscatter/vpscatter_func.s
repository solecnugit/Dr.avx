.text
.macro scatter name, op, index, data, scale
.globl \name
.type \name, @function
\name:
    vmovdqu64 (%rsi), %zmm10
    vmovdqu64 (%rsi), %zmm20
    vmovdqu64 (%rdi), %zmm11
    vmovdqu64 (%rdi), %zmm31
    kmovw %edx, %k4
    mov %rcx, %r10
    mov %rdi, -8(%rsp)
    cmp %rcx, %r10
    \op %\data, \scale(%r10,%\index,\scale){%k4}
    jne 1f
    cmp %rdi, -8(%rsp)
    jne 1f
    kmovw %k4, %eax
    ret
1:  mov $-1, %eax
    ret
.endm
.macro same name, op, scale
    scatter \name\()x, \op, xmm20, xmm11, \scale
    scatter \name\()y, \op, ymm10, ymm11, \scale
    scatter \name\()z, \op, zmm20, zmm31, \scale
.endm
.macro dq name, op
    scatter \name\()x, \op, xmm20, xmm11, 8
    scatter \name\()y, \op, xmm10, ymm31, 8
    scatter \name\()z, \op, ymm20, zmm11, 8
.endm
.macro qd name, op
    scatter \name\()x, \op, xmm20, xmm31, 4
    scatter \name\()y, \op, ymm10, xmm11, 4
    scatter \name\()z, \op, zmm20, ymm31, 4
.endm
same dd, vpscatterdd, 4
same ds, vscatterdps, 4
dq dq, vpscatterdq
dq dp, vscatterdpd
qd qd, vpscatterqd
qd qs, vscatterqps
same qq, vpscatterqq, 8
same qp, vscatterqpd, 8
.section .note.GNU-stack,"",@progbits
