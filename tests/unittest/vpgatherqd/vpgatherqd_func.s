.text
.macro gather name, op, index, dst, full
.globl \name
.type \name, @function
\name:
    vmovdqu64 (%rsi), %zmm20
    vmovdqu64 (%rsi), %zmm3
    vmovdqu64 (%rcx), %\full
    kmovw %edx, %k2
    \op 4(%rdi,%\index,4), %\dst{%k2}
    vmovdqu64 %\full, (%rcx)
    kmovw %k2, %eax
    ret
.endm
gather gather2, vpgatherqd, xmm3, xmm0, zmm0
gather gather4, vpgatherqd, ymm3, xmm0, zmm0
gather gather8, vpgatherqd, zmm20, ymm17, zmm17
gather gather2ps, vgatherqps, xmm20, xmm17, zmm17
gather gather4ps, vgatherqps, ymm20, xmm0, zmm0
gather gather8ps, vgatherqps, zmm3, ymm0, zmm0
.section .note.GNU-stack,"",@progbits
