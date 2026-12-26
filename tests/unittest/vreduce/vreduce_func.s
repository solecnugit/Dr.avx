.text
.macro save
    vmovdqu64 %zmm21, (%rsi)
    vstmxcsr 64(%rsi)
    vldmxcsr (%rcx)
    vmovdqu64 (%rdi), %zmm21
    add $68, %rsi
.endm
.globl reduce
.type reduce, @function
reduce:
    kmovw %edx, %k1
    vldmxcsr (%rcx)
    vmovdqu64 (%rdi), %zmm21
    vmovdqu64 (%rdi), %zmm22
    .irp mode,0,1,2,3,4,9,10,0x31,0x42,0xf4,0xfc
        vreducess $\mode, %xmm21, %xmm22, %xmm21
        save
        vreducesd $\mode, (%rdi), %xmm22, %xmm21
        save
        jmp 1f
1:
    .endr
    vreduceps $0x34, %zmm21, %zmm21{%k1}
    save
    vreducepd $0x52, (%rdi), %zmm21{%k1}{z}
    save
    vreduceps $0x99, (%rdi){1to8}, %ymm21{%k1}{z}
    save
    vreducepd $0x12, (%rdi){1to2}, %xmm21{%k1}
    save
    vreducess $1, (%rdi), %xmm22, %xmm21{%k1}{z}
    save
    vreducesd $4, {sae}, %xmm21, %xmm22, %xmm21{%k1}
    save
    vreducepd $0x04, {sae}, %zmm21, %zmm21
    save
    vreduceps $0x71, {sae}, %zmm21, %zmm21
    save
    ret
.section .note.GNU-stack,"",@progbits
