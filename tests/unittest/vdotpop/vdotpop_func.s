.text
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.globl dot_pop
.type dot_pop, @function
dot_pop:
    kmovw %edx, %k1
    vmovdqu64 64(%rdi), %zmm1
    vmovdqu64 128(%rdi), %zmm21
    .irp op,vpdpbusd,vpdpbusds,vpdpwssd,vpdpwssds
        vmovdqu64 (%rdi), %zmm26
        \op %zmm21, %zmm1, %zmm26{%k1}
        save
        \op (%rcx), %zmm26, %zmm26{%k1}{z}
        save
        \op 4(%rcx){1to16}, %zmm1, %zmm26{%k1}
        save
        \op %ymm26, %ymm21, %ymm26
        save
        \op %xmm1, %xmm21, %xmm26{%k1}{z}
        save
        jmp 1f
1:
    .endr
    .irp op,vpopcntd,vpopcntq
        vmovdqu64 (%rdi), %zmm26
        \op %zmm26, %zmm26{%k1}
        save
        \op (%rcx), %zmm26{%k1}{z}
        save
        \op %ymm1, %ymm26
        save
        \op %xmm21, %xmm26{%k1}
        save
    .endr
    vpopcntd 4(%rcx){1to16}, %zmm26{%k1}
    save
    vpopcntq 8(%rcx){1to4}, %ymm26{%k1}{z}
    save
    ret
.section .note.GNU-stack,"",@progbits
