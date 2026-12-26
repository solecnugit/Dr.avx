.text
.globl vpternlog_func
.type vpternlog_func, @function
vpternlog_func:
    vmovdqu64 64(%rdi), %zmm20
    kmovq %rdx, %k1
    .set imm, 0
    .rept 256
        vmovdqu64 (%rdi), %zmm30
        vpternlogd $imm, 128(%rdi), %zmm20, %zmm30{%k1}
        vmovdqu64 %zmm30, (%rsi)
        vmovdqu64 (%rdi), %zmm0
        vpternlogq $imm, 128(%rdi){1to4}, %ymm20, %ymm0{%k1}{z}
        vmovdqu64 %zmm0, 64(%rsi)
        add $128, %rsi
        .set imm, imm+1
        jmp 1f
1:
    .endr
    vpternlogd $0x96, %xmm20, %xmm20, %xmm20
    vmovdqu64 %zmm20, (%rsi)
    ret
.section .note.GNU-stack,"",@progbits
