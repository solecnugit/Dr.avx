.text
.macro save
    vmovdqu64 %zmm23, (%rdx)
    vstmxcsr 64(%rdx)
    vldmxcsr (%r8)
    vmovdqu64 (%rdi), %zmm23
    add $68, %rdx
.endm
.globl scale
.type scale, @function
scale:
    kmovw %ecx, %k1
    vldmxcsr (%r8)
    vmovdqu64 (%rdi), %zmm23
    vmovdqu64 (%rsi), %zmm2
    vscalefss %xmm2, %xmm23, %xmm23{%k1}
    save
    vscalefsd (%rsi), %xmm23, %xmm23{%k1}{z}
    save
    vscalefps (%rsi), %zmm23, %zmm23{%k1}{z}
    save
    vscalefpd %zmm2, %zmm23, %zmm23{%k1}
    save
    vscalefps (%rsi){1to8}, %ymm23, %ymm23{%k1}
    save
    vscalefpd (%rsi){1to2}, %xmm23, %xmm23{%k1}{z}
    save
    vscalefpd {rd-sae}, %zmm2, %zmm23, %zmm23
    save
    vscalefps {ru-sae}, %zmm2, %zmm23, %zmm23
    save
    vscalefss {rz-sae}, %xmm2, %xmm23, %xmm23
    save
    vscalefsd {rn-sae}, %xmm2, %xmm23, %xmm23
    save
    ret
.section .note.GNU-stack,"",@progbits
