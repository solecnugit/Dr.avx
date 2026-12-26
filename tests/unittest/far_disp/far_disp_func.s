# Every case runs twice: once with a displacement that overflows disp32 when
# a part offset is added, once with a small one. Both must agree.
.macro LOADS d, b, o, vl, r
    .irp op, vmovdqu64, "{evex} vmovntdqa"
        vpternlogd $0xff, %zmm\r, %zmm\r, %zmm\r
        \op \d(\b), %\vl\r
        STEP \b, \o, \r
    .endr
    .irp op, vmovdqu32, vmovdqu16, vpexpandd
        vpternlogd $0xff, %zmm\r, %zmm\r, %zmm\r
        \op \d(\b), %\vl\r{%k3}
        STEP \b, \o, \r
    .endr
    vmovdqu8 \d(\b), %\vl\r{%k3}{z}
    STEP \b, \o, \r
    .irp op, "{evex} vpmovzxbw", "{evex} vcvtps2pd", "{evex} vcvtdq2ps"
        \op \d(\b), %\vl\r
        STEP \b, \o, \r
    .endr
    .irp op, vpblendmd, vaddps, vpaddd, vfmadd231ps, vpsllvd, vpshufb
        vmovdqu64 %zmm29, %zmm\r
        \op \d(\b), %\vl\()29, %\vl\r{%k3}
        STEP \b, \o, \r
    .endr
    vmovdqu64 %zmm29, %zmm\r
    vpternlogd $0xca, \d(\b), %\vl\()29, %\vl\r
    STEP \b, \o, \r
    valignd $3, \d(\b), %\vl\()29, %\vl\r
    STEP \b, \o, \r
    vpcmpd $1, \d(\b), %\vl\()29, %k4{%k3}
    kmovq %k4, (\o)
    STEP \b, \o
    .ifnc \vl, xmm
        vpermd \d(\b), %\vl\()29, %\vl\r
        STEP \b, \o, \r
        vbroadcasti32x4 \d(\b), %\vl\r
        STEP \b, \o, \r
        vshufi32x4 $1, \d(\b), %\vl\()29, %\vl\r
        STEP \b, \o, \r
    .endif
    vmovdqu64 %zmm29, %zmm\r
    kxnorw %k0, %k0, %k5
    vpgatherdd \d(\b,%\vl\()28,4), %\vl\r{%k5}
    STEP \b, \o, \r
.endm

.macro STORES d, b, o, vl, r
    vpaddd %zmm29, %zmm29, %zmm\r
    .irp op, vmovdqu64, vmovntdq, vpmovdb
        \op %\vl\r, \d(\b)
        STEP \b, \o
    .endr
    .irp op, vmovdqu32, vmovdqu16, vmovdqu8, vpcompressd
        \op %\vl\r, \d(\b){%k3}
        STEP \b, \o
    .endr
    kxnorw %k0, %k0, %k5
    vpscatterdd %\vl\r, \d(\b,%\vl\()28,4){%k5}
    STEP \b, \o
.endm

.macro STEP b, o, r
    .ifnb \r
        vmovdqu64 %zmm\r, (\o)
    .endif
    add $64, \b
    add $64, \o
.endm

.macro ALL d, b, o
    .irp vl, xmm, ymm, zmm
        .irp r, 1, 17
            LOADS \d, \b, \o, \vl, \r
            STORES \d, \b, \o, \vl, \r
        .endr
    .endr
.endm

.text
# far_disp_func(far base, near base, far out, near out, k3)
.globl far_disp_func
.type far_disp_func, @function
far_disp_func:
    kmovq %r8, %k3
    vmovdqu64 lanes(%rip), %zmm28
    vmovdqu64 data(%rip), %zmm29
    ALL 0x7ffffffa, %rdi, %rdx
    ALL 0x40, %rsi, %rcx
    ret

.section .rodata
.balign 64
lanes:
    .long 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
data:
    .long 0x3f800001, 0x40000003, 0xc0400005, 0x40800007, 0x3e000009, 0x4100000b, 0xc1100c0d, 0x0102030f
    .long 0x0f0e0d0c, 0x41a00011, 0x3c000013, 0xc2000015, 0x42100017, 0x00000019, 0x4200001b, 0x3f00001d
.section .note.GNU-stack,"",@progbits
