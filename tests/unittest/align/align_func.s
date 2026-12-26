.text
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.macro check n
    vmovdqu64 64(%rdi), %zmm26
    valignd $\n, %zmm26, %zmm2, %zmm26{%k3}
    save
    valignq $\n, 64(%rdi), %zmm26, %zmm26{%k3}{z}
    save
    valignd $\n, 64(%rdi){1to8}, %ymm2, %ymm26{%k3}
    save
    valignq $\n, 64(%rdi){1to4}, %ymm2, %ymm26{%k3}
    save
    valignd $\n, %xmm26, %xmm2, %xmm26
    save
    valignq $\n, 64(%rdi), %xmm2, %xmm26{%k3}
    save
    vpalignr $\n, %zmm2, %zmm26, %zmm26{%k3}
    save
    vpalignr $\n, 64(%rdi), %ymm2, %ymm26{%k3}{z}
    save
    vpalignr $\n, %xmm26, %xmm2, %xmm26{%k3}
    save
.endm
.globl align_vectors
.type align_vectors, @function
align_vectors:
    kmovq %rdx, %k3
    vmovdqu64 (%rdi), %zmm2
    .irp shift,0,1,3,4,5,7,8,11,15,16,31,255
        check \shift
    .endr
    ret
.section .note.GNU-stack,"",@progbits
