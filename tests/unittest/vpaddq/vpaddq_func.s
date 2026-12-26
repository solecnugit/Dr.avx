.text
.globl add
.type add, @function
add:
    vmovdqu64 (%rdi), %zmm25
    vpaddq 16(%rdi), %xmm25, %xmm25
    vmovdqu64 %zmm25, (%rsi)
    vmovdqu64 (%rdi), %zmm10
    vmovdqu64 64(%rdi), %zmm11
    vmovdqu64 128(%rdi), %zmm12
    kmovw %ecx, %k3
    vpaddq %zmm11, %zmm10, %zmm12{%k3}
    vmovdqu64 %zmm12, 64(%rsi)
    vpaddq (%rdx), %zmm12, %zmm30{%k3}{z}
    vmovdqu64 %zmm30, 128(%rsi)
    vpaddq (%rdx){1to8}, %zmm30, %zmm30{%k3}
    vmovdqu64 %zmm30, 192(%rsi)
    vpaddq %ymm30, %ymm10, %ymm30{%k3}{z}
    vmovdqu64 %zmm30, 256(%rsi)
    vpaddq (%rdx){1to2}, %xmm30, %xmm11{%k3}
    vmovdqu64 %zmm11, 320(%rsi)
    ret
.section .note.GNU-stack,"",@progbits
