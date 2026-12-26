.text
.globl classify
.type classify, @function
classify:
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 (%rdi), %zmm2
    kmovw %edx, %k1
    .irp mode,0,1,2,4,8,16,32,64,128,255,0x59
        vfpclassps $\mode, %zmm22, %k0
        kmovq %k0, (%rsi)
        vfpclasspdz $\mode, (%rdi), %k2
        kmovq %k2, 8(%rsi)
        vfpclassss $\mode, %xmm22, %k3{%k1}
        kmovq %k3, 16(%rsi)
        vfpclasssd $\mode, (%rdi), %k3{%k1}
        kmovq %k3, 24(%rsi)
        add $32, %rsi
        jmp 1f
1:
    .endr
    vfpclassps $0xd8, (%rdi){1to16}, %k3{%k1}
    kmovq %k3, (%rsi)
    vfpclasspd $0x23, (%rdi){1to4}, %k3{%k1}
    kmovq %k3, 8(%rsi)
    vfpclassps $0xff, %ymm2, %k3{%k1}
    kmovq %k3, 16(%rsi)
    vfpclasspd $0x7f, %xmm22, %k3{%k1}
    kmovq %k3, 24(%rsi)
    vfpclasspd $0x5a, %zmm2, %k1{%k1}
    kmovq %k1, 32(%rsi)
    mov $-256, %eax
    kmovd %eax, %k2
    vfpclasssd $0xff, (%rcx), %k3{%k2}
    kmovq %k3, 40(%rsi)
    vfpclassps $0xff, (%rcx){1to8}, %k3{%k2}
    kmovq %k3, 48(%rsi)
    vfpclasspdz $0xff, (%rcx), %k3{%k2}
    kmovq %k3, 56(%rsi)
    ret
.section .note.GNU-stack,"",@progbits
