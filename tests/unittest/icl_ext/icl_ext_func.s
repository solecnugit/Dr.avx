/* icl_ext(data, out, mask, mem): rdi = 48 qwords, rsi = 64-byte rows,
 * rdx = opmask, rcx = memory operand (a PROT_NONE page when the mask is zero).
 * GF2P8AFFINE reads its matrix operand even under a zero mask, so it uses rdi.
 * Every row starts from data[0..7] in zmm26 so merging and zeroing show.
 */
.text
.macro reset
    vmovdqu64 (%rdi), %zmm26
.endm
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
/* A destination mask starts all ones so bits the instruction must clear show. */
.macro presetk
    kxnorq %k2, %k2, %k2
.endm
.macro savek
    kmovq %k2, %rax
    vpxorq %zmm27, %zmm27, %zmm27
    vmovdqu64 %zmm27, (%rsi)
    mov %rax, (%rsi)
    add $64, %rsi
.endm
/* VEX-range registers forced to EVEX: the upper bits of zmm2 must become zero. */
.macro save2
    vmovdqa64 %zmm2, %zmm26
    save
.endm
.macro low2
    vmovdqu64 64(%rdi), %zmm2
    vmovdqu64 128(%rdi), %zmm3
.endm
.globl icl_ext
.type icl_ext, @function
icl_ext:
    kmovq %rdx, %k1
    vmovdqu64 64(%rdi), %zmm1
    vmovdqu64 128(%rdi), %zmm21

    .irp op,vpopcntb,vpopcntw
        reset
        \op %zmm21, %zmm26{%k1}
        save
        reset
        \op (%rcx), %zmm26{%k1}{z}
        save
        reset
        \op %ymm1, %ymm26
        save
        reset
        \op %xmm21, %xmm26{%k1}
        save
        reset
        \op %zmm26, %zmm26{%k1}{z}
        save
    .endr

    presetk
    vpshufbitqmb %zmm21, %zmm1, %k2{%k1}
    savek
    presetk
    vpshufbitqmb (%rcx), %zmm21, %k2{%k1}
    savek
    presetk
    vpshufbitqmb %ymm1, %ymm21, %k2
    savek
    presetk
    vpshufbitqmb %xmm21, %xmm1, %k2{%k1}
    savek
    presetk
    reset
    vpshufbitqmb %zmm26, %zmm26, %k2
    savek

    reset
    vgf2p8mulb %zmm21, %zmm1, %zmm26{%k1}
    save
    reset
    vgf2p8mulb (%rcx), %zmm21, %zmm26{%k1}{z}
    save
    reset
    vgf2p8mulb %ymm21, %ymm26, %ymm26
    save
    reset
    vgf2p8mulb %xmm1, %xmm21, %xmm26{%k1}{z}
    save
    reset
    vgf2p8mulb %zmm26, %zmm26, %zmm26
    save

    .irp op,vgf2p8affineqb,vgf2p8affineinvqb
        reset
        \op $0x63, %zmm21, %zmm1, %zmm26{%k1}
        save
        reset
        \op $0x00, 256(%rdi), %zmm21, %zmm26{%k1}{z}
        save
        reset
        \op $0xa5, 264(%rdi){1to8}, %zmm1, %zmm26{%k1}
        save
        reset
        \op $0x5c, %ymm1, %ymm21, %ymm26
        save
        reset
        \op $0xff, %xmm21, %xmm1, %xmm26{%k1}
        save
        reset
        \op $0x11, 272(%rdi){1to2}, %xmm21, %xmm26{%k1}{z}
        save
        reset
        \op $0x3c, %zmm26, %zmm26, %zmm26
        save
    .endr

    .irp op,vaesenc,vaesenclast,vaesdec,vaesdeclast
        reset
        \op %zmm21, %zmm1, %zmm26
        save
        reset
        \op 256(%rdi), %zmm21, %zmm26
        save
        reset
        \op %ymm1, %ymm21, %ymm26
        save
        reset
        \op %xmm21, %xmm26, %xmm26
        save
        reset
        \op %zmm26, %zmm26, %zmm26
        save
        low2
        {evex} \op %xmm3, %xmm2, %xmm2
        save2
    .endr

    .irp imm,0x00,0x01,0x10,0x11
        reset
        vpclmulqdq $\imm, %zmm21, %zmm1, %zmm26
        save
    .endr
    reset
    vpclmulqdq $0x11, 256(%rdi), %zmm21, %zmm26
    save
    reset
    vpclmulqdq $0x10, %ymm1, %ymm21, %ymm26
    save
    reset
    vpclmulqdq $0xee, %ymm21, %ymm1, %ymm26
    save
    reset
    vpclmulqdq $0x01, %xmm21, %xmm1, %xmm26
    save
    reset
    vpclmulqdq $0x11, %zmm26, %zmm26, %zmm26
    save
    low2
    {evex} vpclmulqdq $0x00, %xmm3, %xmm2, %xmm2
    save2
    ret
.section .note.GNU-stack,"",@progbits
