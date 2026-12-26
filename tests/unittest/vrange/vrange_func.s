.text
.macro save
    vmovdqu64 %zmm21, (%rdx)
    vstmxcsr 64(%rdx)
    vldmxcsr (%r8)
    vmovdqu64 (%rsi), %zmm21
    add $68, %rdx
.endm
.globl range_pair
.type range_pair, @function
range_pair:
    kmovw %ecx, %k1
    vldmxcsr (%r8)
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 (%rsi), %zmm21
    .irp mode,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        vrangess $\mode, %xmm21, %xmm22, %xmm21
        save
        vrangesd $\mode, (%rsi), %xmm22, %xmm21
        save
        jmp 1f
1:
    .endr
    vrangeps $6, %zmm21, %zmm22, %zmm21{%k1}
    save
    vrangepd $7, (%rsi), %zmm22, %zmm21{%k1}{z}
    save
    vrangeps $9, (%rsi){1to8}, %ymm22, %ymm21{%k1}{z}
    save
    vrangepd $12, (%rsi){1to2}, %xmm22, %xmm21{%k1}
    save
    vrangess $13, (%rsi), %xmm22, %xmm21{%k1}{z}
    save
    vrangesd $4, {sae}, %xmm21, %xmm22, %xmm21{%k1}
    save
    vrangepd $8, {sae}, %zmm21, %zmm22, %zmm21
    save
    vrangeps $1, {sae}, %zmm21, %zmm22, %zmm21
    save
    ret
.section .note.GNU-stack,"",@progbits
