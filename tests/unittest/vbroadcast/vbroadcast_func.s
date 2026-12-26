.section .rodata
.Lword: .quad 0xfedcba9876543210
.text
.globl broadcast
.type broadcast, @function
broadcast:
    kmovw %ecx, %k4
    vmovdqu64 (%rdi), %zmm30
    vmovdqu64 (%rdi), %zmm10
    vpbroadcastq .Lword(%rip), %zmm5
    vmovdqu64 %zmm5, (%rsi)
    vbroadcastss (%rdx), %zmm30{%k4}
    vmovdqu64 %zmm30, 64(%rsi)
    vbroadcastsd (%rdx), %zmm10{%k4}{z}
    vmovdqu64 %zmm10, 128(%rsi)
    vpbroadcastd (%rdx), %ymm11{%k4}{z}
    vmovdqu64 %zmm11, 192(%rsi)
    vpbroadcastq (%rdx), %xmm30{%k4}
    vmovdqu64 %zmm30, 256(%rsi)
    mov (%rdi), %rax
    vpbroadcastq %rax, %zmm30{%k4}
    vmovdqu64 %zmm30, 320(%rsi)
    vpbroadcastd %eax, %xmm15{%k4}{z}
    vmovdqu64 %zmm15, 384(%rsi)
    vbroadcastss %xmm30, %ymm30
    vmovdqu64 %zmm30, 448(%rsi)
    vbroadcastsd %xmm30, %ymm12{%k4}{z}
    vmovdqu64 %zmm12, 512(%rsi)
    vpbroadcastd %xmm12, %zmm12{%k4}
    vmovdqu64 %zmm12, 576(%rsi)
    ret

.macro record
    vmovdqu64 %zmm21, (%rsi)
    add $64, %rsi
    vmovdqu64 (%rdi), %zmm21
.endm
.globl tuples
.type tuples, @function
tuples:
    kmovq %rcx, %k4
    vmovdqu64 (%rdi), %zmm21
    vbroadcastf32x4 (%rdx), %zmm21{%k4}
    record
    vbroadcasti64x2 (%rdx), %ymm21{%k4}{z}
    record
    vbroadcastf32x8 (%rdx), %zmm21{%k4}
    record
    vbroadcastf64x4 (%rdx), %zmm21{%k4}{z}
    record
    vbroadcastf32x2 %xmm21, %zmm21{%k4}
    record
    vbroadcasti32x2 (%rdx), %xmm21{%k4}
    record
    vbroadcasti32x4 16(%rdi), %ymm21
    record
    vbroadcasti32x8 32(%rdi), %zmm21
    record
    vbroadcastf64x2 16(%rdi), %zmm21{%k4}
    record
    vbroadcasti64x4 32(%rdi), %zmm21{%k4}
    record
    vpbroadcastb (%rdx), %zmm21{%k4}
    record
    vpbroadcastw (%rdx), %zmm21{%k4}{z}
    record
    vpbroadcastb %ecx, %ymm21{%k4}
    record
    vpbroadcastw %ecx, %xmm21{%k4}{z}
    record
    vpbroadcastw %xmm21, %zmm21
    record
    vpbroadcastb %xmm21, %xmm21{%k4}
    record
    vpbroadcastmb2q %k4, %zmm21
    record
    vpbroadcastmw2d %k4, %ymm21
    record
    ret
.section .note.GNU-stack,"",@progbits
