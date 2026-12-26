.text
.globl masked_move_func
.type masked_move_func, @function
masked_move_func:
    kmovq %rdx, %k3
    vmovdqu64 (%rsi), %zmm29
    .irp vl, zmm, ymm, xmm
        .irp op, vmovdqa64, vmovdqa32, vmovdqu64, vmovdqu32, vmovdqu16, vmovdqu8, vmovaps, vmovapd, vmovups, vmovupd
            vmovdqu64 (%rdi), %zmm0
            \op %\vl\()29, %\vl\()0{%k3}
            vmovdqu64 %zmm0, (%rcx)
            vmovdqu64 (%rdi), %zmm17
            \op (%rsi), %\vl\()17{%k3}{z}
            vmovdqu64 %zmm17, 64(%rcx)
            \op %\vl\()29, 128(%rcx){%k3}
            add $192, %rcx
        .endr
        .irp op, vpblendmb, vpblendmw, vpblendmd, vpblendmq, vblendmps, vblendmpd
            vmovdqu64 (%rdi), %zmm18
            \op %\vl\()29, %\vl\()18, %\vl\()18{%k3}
            vmovdqu64 %zmm18, (%rcx)
            \op (%rsi), %\vl\()18, %\vl\()1{%k3}{z}
            vmovdqu64 %zmm1, 64(%rcx)
            add $128, %rcx
        .endr
    .endr
    ret
.globl masked_move_guard
.type masked_move_guard, @function
masked_move_guard:
    kmovq %rsi, %k3
    .irp op, vmovdqu8, vmovdqu16, vmovdqu32, vmovdqu64
        \op (%rdi), %zmm1{%k3}
        \op %zmm1, (%rdi){%k3}
    .endr
    ret
.section .note.GNU-stack,"",@progbits
