.text
.macro check op,dst
    vmovdqu64 (%rdi), %zmm26
    \op %zmm26, %\dst\()26{%k3}
    vmovdqu64 %zmm26, (%rsi)
    \op %ymm2, %xmm26{%k3}{z}
    vmovdqu64 %zmm26, 64(%rsi)
    \op %xmm2, %xmm26{%k3}
    vmovdqu64 %zmm26, 128(%rsi)
    \op %xmm2, 192(%rsi){%k3}
    \op %ymm2, 256(%rsi)
    \op %zmm2, 320(%rsi){%k3}
    \op %xmm2, 384(%rsi)
    add $448, %rsi
.endm
.globl narrow
.type narrow, @function
narrow:
    kmovd %edx, %k3
    vmovdqu64 (%rdi), %zmm2
    check vpmovwb, ymm
    check vpmovswb, ymm
    check vpmovuswb, ymm
    check vpmovdb, xmm
    check vpmovsdb, xmm
    check vpmovusdb, xmm
    check vpmovdw, ymm
    check vpmovsdw, ymm
    check vpmovusdw, ymm
    check vpmovqb, xmm
    check vpmovsqb, xmm
    check vpmovusqb, xmm
    check vpmovqw, xmm
    check vpmovsqw, xmm
    check vpmovusqw, xmm
    check vpmovqd, ymm
    check vpmovsqd, ymm
    check vpmovusqd, ymm
    ret
.globl boundary
.type boundary, @function
boundary:
    vmovdqu64 (%rdi), %zmm21
    mov $-1, %eax
    kmovd %eax, %k3
    vpmovqb %xmm21, -2(%rsi){%k3}
    mov $1, %eax
    kmovd %eax, %k3
    vpmovwb %zmm21, -1(%rsi){%k3}
    mov $-4, %eax
    kmovd %eax, %k3
    vpmovqd %xmm21, (%rsi){%k3}
    ret
.section .note.GNU-stack,"",@progbits
