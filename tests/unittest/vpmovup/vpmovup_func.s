.text
.macro check op,src,width,tuple
    vmovdqu64 (%rdi), %zmm26
    \op %\src\()26, %zmm26{%k3}
    vmovdqu64 %zmm26, (%rsi)
    \op %xmm2, %ymm26{%k3}{z}
    vmovdqu64 %zmm26, 64(%rsi)
    \op %xmm26, %xmm3{%k3}
    vmovdqu64 %zmm3, 128(%rsi)
    \op (%rdi), %zmm26{%k3}{z}
    vmovdqu64 %zmm26, 192(%rsi)
    \op (%rdi), %ymm26{%k3}
    vmovdqu64 %zmm26, 256(%rsi)
    \op -\tuple(%rcx), %xmm26
    vmovdqu64 %zmm26, 320(%rsi)
    \op -\width(%rcx), %zmm3{%k1}
    vmovdqu64 %zmm3, 384(%rsi)
    \op (%rcx), %xmm3{%k2}{z}
    vmovdqu64 %zmm3, 448(%rsi)
    vmovdqu64 (%rdi), %zmm3
    \op %\src\()3, %zmm3
    vmovdqu64 %zmm3, 512(%rsi)
    \op %xmm26, %ymm3
    vmovdqu64 %zmm3, 576(%rsi)
    \op -4*\tuple(%rcx), %zmm26
    vmovdqu64 %zmm26, 640(%rsi)
    \op -2*\tuple(%rcx), %ymm26
    vmovdqu64 %zmm26, 704(%rsi)
    \op %xmm26, %xmm26
    vmovdqu64 %zmm26, 768(%rsi)
    jne .Lbad
    add $832, %rsi
    cmp %rdi, %rdi
    jmp 1f
1:
.endm
.globl widen
.type widen, @function
widen:
    kmovd %edx, %k3
    mov $1, %eax
    kmovd %eax, %k1
    mov $-256, %eax
    kmovd %eax, %k2
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm3
    cmp %rdi, %rdi
    .if signed_input
        check vpmovsxbw, ymm, 1, 8
        check vpmovsxbd, xmm, 1, 4
        check vpmovsxbq, xmm, 1, 2
        check vpmovsxwd, ymm, 2, 8
        check vpmovsxwq, xmm, 2, 4
        check vpmovsxdq, ymm, 4, 8
    .else
        check vpmovzxbw, ymm, 1, 8
        check vpmovzxbd, xmm, 1, 4
        check vpmovzxbq, xmm, 1, 2
        check vpmovzxwd, ymm, 2, 8
        check vpmovzxwq, xmm, 2, 4
        check vpmovzxdq, ymm, 4, 8
    .endif
    xor %eax, %eax
    ret
.Lbad:
    mov $1, %eax
    ret
.section .note.GNU-stack,"",@progbits
