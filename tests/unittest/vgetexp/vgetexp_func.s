.text
.macro save
    vmovdqu64 %zmm25, (%rsi)
    vstmxcsr 64(%rsi)
    vldmxcsr (%rcx)
    add $68, %rsi
.endm
.globl exponents
.type exponents, @function
exponents:
    kmovw %edx, %k2
    vldmxcsr (%rcx)
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm25
    vgetexpps %zmm25, %zmm25{%k2}
    save
    vgetexppd (%rdi), %zmm25{%k2}{z}
    save
    vgetexpps {sae}, %zmm2, %zmm25
    save
    vgetexppd {sae}, %zmm2, %zmm25{%k2}
    save
    vgetexpps (%rdi){1to8}, %ymm25{%k2}{z}
    save
    vgetexppd (%rdi){1to4}, %ymm25{%k2}
    save
    vgetexpps %xmm2, %xmm25
    save
    vgetexppd %xmm2, %xmm25
    save
    vgetexpss (%rdi), %xmm2, %xmm25{%k2}
    save
    vgetexpsd {sae}, %xmm2, %xmm25, %xmm25{%k2}{z}
    save
    vgetexpss %xmm2, %xmm25, %xmm25{%k2}{z}
    save
    vgetexpsd (%rdi), %xmm2, %xmm25{%k2}
    save
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        vgetmantps $\n, (%rdi), %zmm25{%k2}{z}
        save
        vgetmantpd $\n, %zmm2, %zmm25{%k2}
        save
    .endr
    vgetmantss $6, (%rdi), %xmm2, %xmm25{%k2}
    save
    vgetmantsd $8, {sae}, %xmm2, %xmm25, %xmm25{%k2}{z}
    save
    vgetmantps $5, (%rdi){1to8}, %ymm25{%k2}
    save
    vgetmantpd $11, {sae}, %zmm25, %zmm25
    save
    ret
.section .note.GNU-stack,"",@progbits
