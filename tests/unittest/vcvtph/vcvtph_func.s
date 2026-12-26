.text
.globl convert
.type convert, @function
convert:
    kmovw %ecx, %k3
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm26
    vcvtps2ph $4, {sae}, %zmm2, %ymm26{%k3}
    vmovdqu64 %zmm26, (%rdx)
    vstmxcsr 480(%rdx)
    vcvtph2ps {sae}, %ymm26, %zmm26{%k3}{z}
    vmovdqu64 %zmm26, 64(%rdx)
    vcvtps2ph $1, %zmm2, 128(%rdx){%k3}
    vcvtph2ps 128(%rdx), %zmm26{%k3}
    vmovdqu64 %zmm26, 192(%rdx)
    vcvtps2ph $3, %ymm2, %xmm2{%k3}{z}
    vmovdqu64 %zmm2, 256(%rdx)
    vcvtph2ps (%rsi), %xmm26{%k3}
    vmovdqu64 %zmm26, 320(%rdx)
    vcvtps2ph $0, %xmm26, (%rsi){%k3}
    vmovq (%rsi), %xmm4
    vmovq %xmm4, 384(%rdx)
    vcvtps2ph $0, %xmm26, %xmm26{%k3}
    vmovdqu64 %zmm26, 400(%rdx)
    ret
.section .note.GNU-stack,"",@progbits
