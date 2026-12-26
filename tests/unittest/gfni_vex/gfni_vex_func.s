/* gfni_vex(data, out): rdi = 32 qwords, rsi = 64-byte rows. */
.text
.macro reset reg
    vmovdqu64 (%rdi), %zmm\reg
.endm
.macro save reg
    vmovdqu64 %zmm\reg, (%rsi)
    add $64, %rsi
.endm
.globl gfni_vex
.type gfni_vex, @function
gfni_vex:
    vmovdqu64 64(%rdi), %zmm2
    vmovdqu64 128(%rdi), %zmm12
    vmovdqu64 160(%rdi), %zmm15
    /* Legacy SSE: dst is also the first source; memory must be 16-byte aligned. */
    reset 1
    gf2p8mulb %xmm2, %xmm1
    save 1
    reset 9
    gf2p8mulb 192(%rdi), %xmm9
    save 9
    reset 1
    gf2p8affineqb $0x63, %xmm12, %xmm1
    save 1
    reset 10
    gf2p8affineqb $0x00, 208(%rdi), %xmm10
    save 10
    reset 3
    gf2p8affineinvqb $0xa5, %xmm2, %xmm3
    save 3
    reset 3
    gf2p8affineinvqb $0x11, 224(%rdi), %xmm3
    save 3
    /* VEX, 128 and 256 bits, register and memory, low and high registers. */
    .irp op,vgf2p8affineqb,vgf2p8affineinvqb
        reset 1
        \op $0x63, %xmm12, %xmm2, %xmm1
        save 1
        reset 14
        \op $0x05, 192(%rdi), %ymm2, %ymm14
        save 14
        reset 1
        \op $0xc3, %ymm2, %ymm12, %ymm1
        save 1
        reset 11
        \op $0x00, 208(%rdi), %xmm12, %xmm11
        save 11
        reset 1
        \op $0x3c, %ymm1, %ymm1, %ymm1
        save 1
    .endr
    reset 1
    vgf2p8mulb %xmm12, %xmm2, %xmm1
    save 1
    reset 1
    vgf2p8mulb 192(%rdi), %ymm12, %ymm1
    save 1
    reset 11
    vgf2p8mulb %ymm15, %ymm2, %ymm11
    save 11
    reset 15
    vgf2p8mulb 192(%rdi), %xmm2, %xmm15
    save 15
    reset 1
    vgf2p8mulb %ymm1, %ymm1, %ymm1
    save 1
    /* An EVEX form right after a VEX one reads the zeroed upper bits. */
    reset 4
    vgf2p8mulb %xmm2, %xmm12, %xmm4
    vgf2p8affineqb $0x63, %zmm2, %zmm4, %zmm5
    save 5
    vzeroupper
    ret
.section .note.GNU-stack,"",@progbits
