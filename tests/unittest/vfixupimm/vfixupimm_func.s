.text
.macro save
    vmovdqu64 %zmm21, (%rdx)
    vstmxcsr 64(%rdx)
    vldmxcsr (%r8)
    vmovdqu64 (%rsi), %zmm21
    add $68, %rdx
.endm
.globl fixup
.type fixup, @function
fixup:
    kmovw %ecx, %k1
    vldmxcsr (%r8)
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 (%rsi), %zmm21
    vfixupimmps $0x95, %zmm21, %zmm22, %zmm21{%k1}
    save
    vfixupimmpd $0x6a, (%rsi), %zmm22, %zmm21{%k1}{z}
    save
    vfixupimmss $0xff, (%rsi), %xmm22, %xmm21{%k1}
    save
    vfixupimmsd $0xff, %xmm21, %xmm22, %xmm21{%k1}{z}
    save
    vfixupimmps $0x0f, (%rsi){1to8}, %ymm22, %ymm21{%k1}{z}
    save
    vfixupimmpd $0xf0, (%rsi){1to2}, %xmm22, %xmm21{%k1}
    save
    vfixupimmss $0x55, {sae}, %xmm21, %xmm22, %xmm21
    save
    vfixupimmsd $0xaa, {sae}, %xmm21, %xmm22, %xmm21
    save
    vfixupimmpd $0xff, {sae}, %zmm21, %zmm22, %zmm21
    save
    vfixupimmps $0, %zmm21, %zmm22, %zmm21
    save
    ret
.section .note.GNU-stack,"",@progbits
