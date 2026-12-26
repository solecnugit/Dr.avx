.text
.globl packed_mov
.type packed_mov, @function
packed_mov:
    kmovw %edx, %k2
    vmovapd (%rdi), %zmm24
    .irp vl, xmm, ymm, zmm
        .irp op, vmovapd, vmovupd, vmovaps, vmovups
            vmovaps 64(%rdi), %zmm17
            \op %\vl\()24, %\vl\()17{%k2}
            vmovups %zmm17, (%rsi)
            \op (%rdi), %\vl\()1{%k2}{z}
            vmovupd %zmm1, 64(%rsi)
            \op %\vl\()24, 128(%rsi){%k2}
            add $192, %rsi
        .endr
    .endr
    kxorw %k2, %k2, %k2
    vmovups (%rcx), %zmm16{%k2}{z}
    vmovupd %zmm16, (%rcx){%k2}
    ret
.section .note.GNU-stack,"",@progbits
