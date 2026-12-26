.text
.globl scalar_fp
.type scalar_fp, @function
scalar_fp:
    kmovw %ecx, %k3
    vmovdqu64 (%rdi), %zmm10
    vmovdqu64 64(%rdi), %zmm11
    vmovdqu64 128(%rdi), %zmm12
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 64(%rdi), %zmm23
    vmovdqu64 128(%rdi), %zmm24
    vaddss {ru-sae}, %xmm11, %xmm10, %xmm12{%k3}
    vmovdqu64 %zmm12, (%rdx)
    vaddsd %xmm23, %xmm22, %xmm24{%k3}
    vmovdqu64 %zmm24, 64(%rdx)
    vsubss %xmm23, %xmm22, %xmm12{%k3}{z}
    vmovdqu64 %zmm12, 128(%rdx)
    vsubsd (%rsi), %xmm10, %xmm24{%k3}
    vmovdqu64 %zmm24, 192(%rdx)
    vmulss (%rsi), %xmm22, %xmm12{%k3}
    vmovdqu64 %zmm12, 256(%rdx)
    vmulsd {rd-sae}, %xmm23, %xmm22, %xmm24
    vmovdqu64 %zmm24, 320(%rdx)
    vdivss %xmm11, %xmm10, %xmm12{%k3}
    vmovdqu64 %zmm12, 384(%rdx)
    vdivsd (%rsi), %xmm22, %xmm24{%k3}{z}
    vmovdqu64 %zmm24, 448(%rdx)
    vminss {sae}, %xmm11, %xmm10, %xmm12{%k3}
    vmovdqu64 %zmm12, 512(%rdx)
    vminsd %xmm23, %xmm22, %xmm24{%k3}
    vmovdqu64 %zmm24, 576(%rdx)
    vmaxss (%rsi), %xmm22, %xmm12{%k3}{z}
    vmovdqu64 %zmm12, 640(%rdx)
    vmaxsd {sae}, %xmm23, %xmm22, %xmm24{%k3}
    vmovdqu64 %zmm24, 704(%rdx)
    vsqrtss %xmm23, %xmm10, %xmm12{%k3}
    vmovdqu64 %zmm12, 768(%rdx)
    vsqrtsd (%rsi), %xmm22, %xmm24{%k3}
    vmovdqu64 %zmm24, 832(%rdx)
    vcvtss2sd (%rsi), %xmm22, %xmm22{%k3}
    vmovdqu64 %zmm22, 896(%rdx)
    vcvtsd2ss {rz-sae}, %xmm11, %xmm10, %xmm11{%k3}{z}
    vmovdqu64 %zmm11, 960(%rdx)
    # A second scalar write must clear the upper bytes again after a full
    # write filled them.
    vmulsd %xmm23, %xmm22, %xmm24{%k3}
    vmovdqu64 64(%rdi), %zmm24
    vmulsd %xmm23, %xmm22, %xmm24{%k3}
    vmovdqu64 %zmm24, 1024(%rdx)
    vaddsd {rn-sae}, %xmm11, %xmm10, %xmm12
    vpternlogd $0xff, %zmm12, %zmm12, %zmm12
    vaddsd {rn-sae}, %xmm11, %xmm10, %xmm12
    vmovdqu64 %zmm12, 1088(%rdx)
    ret
.section .note.GNU-stack,"",@progbits
