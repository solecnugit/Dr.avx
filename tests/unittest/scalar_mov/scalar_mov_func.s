.text
.globl int_moves
.type int_moves, @function
int_moves:
    vmovdqu64 (%rdi), %zmm29
    vmovq %xmm29, 16(%rsi)
    vmovq 16(%rsi), %xmm28
    vmovq %xmm28, %rax
    vmovq %rax, %xmm24
    vmovq %xmm24, %xmm12
    vmovdqu64 %zmm12, 64(%rsi)
    vmovd %xmm29, %eax
    vmovd %eax, %xmm18
    vmovd %xmm18, 4(%rsi)
    vmovd 4(%rsi), %xmm20
    vmovdqu64 %zmm20, 128(%rsi)
    ret

.macro moves name, op
.globl \name
.type \name, @function
\name:
    vmovdqu64 (%rdi), %zmm29
    vmovdqu64 64(%rdi), %zmm23
    vmovdqu64 128(%rdi), %zmm11
    kmovw %ecx, %k3
    \op %xmm29, %xmm23, %xmm11{%k3}
    vmovdqu64 %zmm11, (%rsi)
    \op %xmm11, %xmm23, %xmm23{%k3}{z}
    vmovdqu64 %zmm23, 64(%rsi)
    \op (%rdx), %xmm29{%k3}
    vmovdqu64 %zmm29, 128(%rsi)
    \op (%rdx), %xmm10{%k3}{z}
    vmovdqu64 %zmm10, 192(%rsi)
    \op %xmm23, (%rdx){%k3}
    \op 8(%rdi), %xmm25
    \op %xmm25, 256(%rsi)
    ret
.endm
moves float_moves, vmovss
moves double_moves, vmovsd

.globl half_moves
.type half_moves, @function
half_moves:
    vmovdqu64 (%rdi), %zmm29
    vmovdqu64 64(%rdi), %zmm23
    vmovdqu64 128(%rdi), %zmm11
    vmovhlps %xmm29, %xmm23, %xmm11
    vmovdqu64 %zmm11, (%rsi)
    vmovlhps %xmm11, %xmm29, %xmm29
    vmovdqu64 %zmm29, 64(%rsi)
    vmovlps 8(%rdi), %xmm23, %xmm23
    vmovdqu64 %zmm23, 128(%rsi)
    vmovhps 16(%rdi), %xmm11, %xmm24
    vmovdqu64 %zmm24, 192(%rsi)
    vmovlpd 24(%rdi), %xmm24, %xmm12
    vmovdqu64 %zmm12, 256(%rsi)
    vmovhpd 32(%rdi), %xmm12, %xmm25
    vmovdqu64 %zmm25, 320(%rsi)
    vmovlps %xmm23, 385(%rsi)
    vmovhps %xmm24, 393(%rsi)
    vmovlpd %xmm25, 401(%rsi)
    vmovhpd %xmm25, 409(%rsi)
    ret
.section .note.GNU-stack,"",@progbits
