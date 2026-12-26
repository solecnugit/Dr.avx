.text
.macro save
    vmovdqu64 %zmm24, (%rsi)
    vstmxcsr 64(%rsi)
    add $72, %rsi
    vmovdqu64 (%rdi), %zmm24
.endm
.globl reciprocal
.type reciprocal, @function
reciprocal:
    kmovw %edx, %k1
    vmovdqu64 (%rdi), %zmm24
    vmovdqu64 (%rdi), %zmm2
    vrcp14ps %zmm24, %zmm24{%k1}
    save
    vrcp14pd (%rdi), %zmm24{%k1}{z}
    save
    vrsqrt14ps (%rdi), %zmm24{%k1}
    save
    vrsqrt14pd %zmm2, %zmm24{%k1}{z}
    save
    vrcp14ss %xmm24, %xmm2, %xmm24{%k1}
    save
    vrcp14sd (%rdi), %xmm2, %xmm24{%k1}{z}
    save
    vrsqrt14ss (%rdi), %xmm2, %xmm24{%k1}
    save
    vrsqrt14sd %xmm24, %xmm2, %xmm24{%k1}{z}
    save
    vrcp14ps (%rdi){1to8}, %ymm24{%k1}
    save
    vrsqrt14pd (%rdi){1to2}, %xmm24{%k1}{z}
    save
    ret
.section .note.GNU-stack,"",@progbits
