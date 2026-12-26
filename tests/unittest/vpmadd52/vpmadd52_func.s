.text
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.globl madd52
.type madd52, @function
madd52:
    kmovw %edx, %k1
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 64(%rdi), %zmm21
    .irp op,vpmadd52luq,vpmadd52huq
        vmovdqu64 (%rdi), %zmm26
        \op %zmm21, %zmm26, %zmm26{%k1}
        save
        \op (%rcx), %zmm1, %zmm26{%k1}{z}
        save
        \op 8(%rcx){1to8}, %zmm1, %zmm26{%k1}
        save
        \op %zmm26, %zmm26, %zmm26
        save
        \op %ymm26, %ymm21, %ymm26{%k1}
        save
        \op %xmm1, %xmm21, %xmm26{%k1}{z}
        save
        jmp 1f
1:
    .endr
    ret
.section .note.GNU-stack,"",@progbits
