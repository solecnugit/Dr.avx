.text
.globl round_scale
.type round_scale, @function
round_scale:
    mov %rdi, -8(%rsp)
    kmovw %ecx, %k3
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 64(%rdi), %zmm26
    vmovdqu64 128(%rdi), %zmm28
    vrndscaless $9, %xmm2, %xmm2, %xmm2
    vmovdqu64 %zmm2, (%rdx)
    vmovdqu64 (%rdi), %zmm2
    vrndscalesd $0x34, {sae}, %xmm2, %xmm26, %xmm28{%k3}
    vmovdqu64 %zmm28, 64(%rdx)
    vrndscaless $0xf2, (%rsi), %xmm26, %xmm26{%k3}{z}
    vmovdqu64 %zmm26, 128(%rdx)
    vrndscalesd $0x01, (%rsi), %xmm2, %xmm26{%k3}
    vmovdqu64 %zmm26, 192(%rdx)
    vrndscaleps $0x31, %zmm2, %zmm28{%k3}
    vmovdqu64 %zmm28, 256(%rdx)
    vrndscalepd $0xf2, %zmm2, %zmm28{%k3}{z}
    vmovdqu64 %zmm28, 320(%rdx)
    vrndscaleps $0x42, (%rsi){1to8}, %ymm26{%k3}
    vmovdqu64 %zmm26, 384(%rdx)
    vrndscalepd $0x81, (%rsi), %xmm26{%k3}{z}
    vmovdqu64 %zmm26, 448(%rdx)
    vrndscalepd $0x24, {sae}, %zmm2, %zmm26
    vmovdqu64 %zmm26, 512(%rdx)
    vrndscaleps $0x04, %zmm2, %zmm2
    vmovdqu64 %zmm2, 576(%rdx)
    xor %eax, %eax
    cmp %rdi, -8(%rsp)
    setne %al
    ret
.section .note.GNU-stack,"",@progbits
