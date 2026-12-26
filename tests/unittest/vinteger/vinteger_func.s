.text
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.macro binary op, bc=0
    vmovdqu64 (%rdi), %zmm26
    \op %zmm2, %zmm26, %zmm26{%k1}{z}
    save
    \op (%rcx), %zmm22, %zmm26{%k1}
    save
    \op %ymm26, %ymm2, %ymm26{%k1}
    save
    \op %xmm22, %xmm2, %xmm26
    save
    .if \bc
        \op (%rcx){1to\bc}, %zmm2, %zmm26{%k1}
        save
    .endif
    jmp 1f
1:
.endm
.globl integer_ops
.type integer_ops, @function
integer_ops:
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 64(%rdi), %zmm2
    kmovq %rdx, %k1
    mov %rdi, -96(%rsp)
    vmovdqu64 (%rdi), %zmm1
    vpaddd %zmm2, %zmm1, %zmm1{%k1}{z}
    vmovdqu64 %zmm1, (%rsi)
    add $64, %rsi
    .irp op, vpaddd,vpsubd,vpmulld,vpandd,vpandnd,vpord,vpxord,vpminsd,vpminud,vpmaxsd,vpmaxud
        binary \op,16
    .endr
    .irp op, vpaddq,vpsubq,vpmullq,vpmuludq,vpmuldq,vpandq,vpandnq,vporq,vpxorq,vpminsq,vpminuq,vpmaxsq,vpmaxuq
        binary \op,8
    .endr
    .irp op, vpaddb,vpaddw,vpsubb,vpsubw,vpaddsb,vpaddsw,vpaddusb,vpaddusw,vpsubsb,vpsubsw,vpsubusb,vpsubusw,vpmullw,vpmulhw,vpmulhuw,vpmulhrsw,vpminsb,vpminub,vpminsw,vpminuw,vpmaxsb,vpmaxub,vpmaxsw,vpmaxuw,vpavgb,vpavgw
        binary \op
    .endr
    .irp op, vpabsb,vpabsw,vpabsd,vpabsq
        \op %zmm22, %zmm26{%k1}
        save
        \op (%rcx), %zmm26{%k1}{z}
        save
        \op %ymm26, %ymm26
        save
        jmp 1f
1:
    .endr
    vpabsq (%rcx){1to8}, %zmm26{%k1}
    save
    vpabsd (%rcx){1to4}, %xmm26{%k1}{z}
    save
    # Pairwise multiplies always read the entire input tuple, even with k1=0.
    lea 64(%rdi), %rcx
    binary vpmaddwd
    binary vpmaddubsw
    xor %eax, %eax
    cmp %rdi, -96(%rsp)
    cmove %rsi, %rax
    ret
.section .note.GNU-stack,"",@progbits
