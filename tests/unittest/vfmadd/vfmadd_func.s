.text
.macro record
    vmovdqu64 %zmm28, (%rdx)
    vstmxcsr 64(%rdx)
    add $72, %rdx
    vldmxcsr -8(%rsp)
    vmovdqu64 128(%rdi), %zmm28
.endm
.globl arithmetic
.type arithmetic, @function
arithmetic:
    vstmxcsr -8(%rsp)
    kmovw %ecx, %k3
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 64(%rdi), %zmm26
    vmovdqu64 128(%rdi), %zmm28
    vfmadd213ps %zmm2, %zmm26, %zmm28{%k3}
    record
    vfmsubadd231pd (%rsi){1to8}, %zmm26, %zmm28{%k3}{z}
    record
    vfnmadd132ss (%rsi), %xmm26, %xmm28{%k3}{z}
    record
    vfnmsub213sd {ru-sae}, %xmm28, %xmm26, %xmm28{%k3}
    record
    vfmsub231ps {rd-sae}, %zmm2, %zmm28, %zmm28
    record
    vfmaddsub132ps (%rsi), %ymm2, %ymm28{%k3}
    record
    vfmadd132sd %xmm2, %xmm26, %xmm28
    record
    vaddps {rz-sae}, %zmm2, %zmm26, %zmm28{%k3}
    record
    vdivpd (%rsi), %zmm26, %zmm28{%k3}{z}
    record
    vdivps (%rsi){1to4}, %xmm28, %xmm28{%k3}
    record
    vsqrtpd {rn-sae}, %zmm2, %zmm28{%k3}
    record
    vsqrtps (%rsi), %ymm28{%k3}{z}
    record
    vmaxps {sae}, %zmm2, %zmm26, %zmm28
    record
    vminpd %zmm2, %zmm26, %zmm28
    record
    vxorps (%rsi){1to16}, %zmm2, %zmm28{%k3}
    record
    vandnpd %ymm28, %ymm26, %ymm28{%k3}{z}
    record
    ret
.section .note.GNU-stack,"",@progbits
