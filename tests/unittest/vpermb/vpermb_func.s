.text
.macro check vl
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rsi), %zmm23
    vpermb %\vl\()2, %\vl\()23, %\vl\()2{%k1}{z}
    vmovdqu64 %zmm2, (%rdx)
    vmovdqu64 (%rdi), %zmm2
    vpermi2b 64(%rdi), %\vl\()2, %\vl\()23{%k1}
    vmovdqu64 %zmm23, 64(%rdx)
    vmovdqu64 (%rsi), %zmm23
    vpermt2b %\vl\()30, %\vl\()23, %\vl\()2{%k1}
    vmovdqu64 %zmm2, 128(%rdx)
    vpermw (%rdi), %\vl\()23, %\vl\()23{%k1}{z}
    vmovdqu64 %zmm23, 192(%rdx)
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rsi), %zmm23
    vpermi2w %\vl\()30, %\vl\()2, %\vl\()23{%k1}
    vmovdqu64 %zmm23, 256(%rdx)
    vmovdqu64 (%rsi), %zmm23
    vpermt2w 64(%rdi), %\vl\()23, %\vl\()2{%k1}
    vmovdqu64 %zmm2, 320(%rdx)
    add $384, %rdx
.endm
.globl permute
.type permute, @function
permute:
    kmovq %rcx, %k1
    vmovdqu64 64(%rdi), %zmm30
    check xmm
    check ymm
    check zmm
    ret
.section .note.GNU-stack,"",@progbits
