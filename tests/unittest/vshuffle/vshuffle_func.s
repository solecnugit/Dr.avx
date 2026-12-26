.text
.macro record
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
    vmovdqu64 128(%rdi), %zmm26
.endm
.globl shuffle
.type shuffle, @function
shuffle:
    kmovq %rdx, %k4
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 64(%rdi), %zmm25
    vmovdqu64 128(%rdi), %zmm26
    vshuff64x2 $0xe4, %zmm26, %zmm2, %zmm26{%k4}
    record
    vshufi32x4 $0x1b, 64(%rdi), %zmm26, %zmm26{%k4}{z}
    record
    vshufi64x2 $0x8e, %ymm2, %ymm25, %ymm26{%k4}
    record
    vshuff32x4 $0xe7, (%rdi){1to16}, %zmm25, %zmm26
    record
    vshufi32x4 $0x2, %ymm25, %ymm2, %ymm26
    record
    vpermilps $0xe4, %zmm25, %zmm26{%k4}
    record
    vpermilpd $0x9c, %zmm26, %zmm26{%k4}{z}
    record
    vpermilps 64(%rdi), %zmm26, %zmm26{%k4}
    record
    vpermilpd (%rdi){1to4}, %ymm2, %ymm26{%k4}
    record
    vpshufb %zmm25, %zmm2, %zmm26{%k4}
    record
    vpshufd $0xb4, 64(%rdi), %zmm26{%k4}{z}
    record
    vpshufhw $0x53, %ymm25, %ymm26{%k4}
    record
    vpshuflw $0xf1, %xmm26, %xmm26{%k4}{z}
    record
    vshufps $0xf8, %zmm26, %zmm2, %zmm26{%k4}
    record
    vshufpd $0xa3, %zmm25, %zmm2, %zmm26{%k4}
    record
    vpunpckhbw (%rdi), %zmm25, %zmm26{%k4}
    record
    vpunpcklwd %xmm26, %xmm2, %xmm26{%k4}{z}
    record
    vunpckhpd (%rdi){1to8}, %zmm26, %zmm26{%k4}
    record
    vpunpckldq %ymm25, %ymm2, %ymm26{%k4}
    record
    vmovddup (%rdi), %xmm26{%k4}
    record
    vmovshdup %zmm25, %zmm26{%k4}{z}
    record
    vmovsldup 64(%rdi), %zmm26{%k4}
    record
    ret
.section .note.GNU-stack,"",@progbits
