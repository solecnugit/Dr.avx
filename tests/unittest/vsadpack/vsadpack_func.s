.text
.macro init
    vmovdqu64 (%rdi), %zmm20
    vmovdqu64 64(%rdi), %zmm2
    kmovq %rdx, %k1
.endm
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.globl sad_ops
.type sad_ops, @function
sad_ops:
    init
    .irp control,0,27,57,99,177,228,255
        vmovdqu64 (%rdi), %zmm26
        vdbpsadbw $\control, %zmm2, %zmm26, %zmm26{%k1}
        save
        vdbpsadbw $\control, 64(%rdi), %zmm20, %zmm26{%k1}{z}
        save
        vdbpsadbw $\control, %ymm26, %ymm2, %ymm26{%k1}
        save
        vdbpsadbw $\control, %xmm20, %xmm2, %xmm26
        save
        jmp 1f
1:
    .endr
    vpsadbw %zmm2, %zmm20, %zmm26
    save
    vpsadbw (%rdi), %ymm26, %ymm26
    save
    vpsadbw %xmm26, %xmm2, %xmm26
    save
    mov %rsi, %rax
    ret
.globl pack_ops
.type pack_ops, @function
pack_ops:
    init
    .irp op,vpacksswb,vpackuswb,vpackssdw,vpackusdw
        vmovdqu64 (%rdi), %zmm26
        \op %zmm2, %zmm26, %zmm26{%k1}
        save
        \op 64(%rdi), %zmm20, %zmm26{%k1}{z}
        save
        \op %ymm26, %ymm2, %ymm26{%k1}
        save
        \op %xmm20, %xmm2, %xmm26
        save
    .endr
    vpackssdw 32(%rdi){1to16}, %zmm2, %zmm26{%k1}
    save
    vpackusdw 36(%rdi){1to4}, %xmm20, %xmm26{%k1}{z}
    save
    mov %rsi, %rax
    ret
.section .note.GNU-stack,"",@progbits
