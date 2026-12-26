.text
.macro save reg
    vmovdqu64 %zmm\reg, (%rsi)
    lea 64(%rsi), %rsi
.endm
.macro seed
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 64(%rdi), %zmm1
    vmovdqu64 128(%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm16
    vmovdqu64 64(%rdi), %zmm17
    vmovdqu64 128(%rdi), %zmm18
.endm
.globl spec_forms
.type spec_forms, @function
spec_forms:
    kmovd %edx, %k1
    mov 16(%rdi), %rax
    mov %rax, -96(%rsp)
    cmp %rax, %rax

    # GPR broadcasts, including Xalan's merge-masked byte broadcast.
    seed
    vpbroadcastd %eax, %ymm3
    save 3
    vpbroadcastw %eax, %ymm3
    save 3
    vpbroadcastb %eax, %xmm3
    save 3
    vpbroadcastq %rax, %xmm3
    save 3
    vpbroadcastb %eax, %ymm3
    save 3
    vpbroadcastb %eax, %ymm1{%k1}
    save 1
    jmp 1f
1:
    # Permutes read the old destination as a table or an index vector.
    seed
    vpermt2w %xmm1, %xmm2, %xmm0
    save 0
    vpermt2w 64(%rdi), %ymm2, %ymm0
    save 0
    vpermt2d %ymm17, %ymm2, %ymm0
    save 0
    vpermt2d 64(%rdi), %ymm2, %ymm0
    save 0
    vpermi2w %xmm1, %xmm0, %xmm2
    save 2
    vmovdqu64 128(%rdi), %zmm2
    vpermi2d %ymm1, %ymm0, %ymm2
    save 2
    vpermt2w %ymm1, %ymm18, %ymm16
    save 16
    vextracti64x2 $1, %ymm1, %xmm3
    save 3
    vextractf64x2 $1, %ymm1, %xmm1
    save 1
    jmp 1f
1:
    # Scalar memory conversions and x264's extended-register arithmetic.
    seed
    mov %rdi, %rcx
    vcvttsd2usi (%rcx), %rcx
    vmovq %rcx, %xmm3
    save 3
    vrndscalesd $10, (%rdi), %xmm1, %xmm1
    save 1
    vcvtusi2ssq (%rdi), %xmm0, %xmm0
    save 0
    vcvtusi2ssl (%rdi), %xmm0, %xmm0
    save 0
    vmulsd %xmm17, %xmm0, %xmm16
    save 16
    vcvtss2sd (%rdi), %xmm0, %xmm18
    save 18
    vdivsd %xmm17, %xmm0, %xmm0
    save 0
    vmulsd 64(%rdi), %xmm16, %xmm16
    save 16
    vminsd %xmm16, %xmm0, %xmm0
    save 0
    jmp 1f
1:
    seed
    vporq %ymm1, %ymm16, %ymm16
    save 16
    vpmullq %ymm1, %ymm0, %ymm0
    save 0
    vpmullq %xmm0, %xmm1, %xmm0
    save 0
    vpaddw %ymm16, %ymm1, %ymm3
    save 3
    vpmuludq %ymm1, %ymm16, %ymm3
    save 3
    vpsubw %ymm2, %ymm17, %ymm3
    save 3
    vpandd %ymm2, %ymm16, %ymm3
    save 3
    vpsubd %ymm16, %ymm1, %ymm3
    save 3
    vpsubw %ymm2, %ymm1, %ymm1{%k1}{z}
    save 1
    jmp 1f
1:
    seed
    {evex} vpsrld $1, (%rdi), %ymm3
    save 3
    vpsravq %xmm2, %xmm1, %xmm1
    save 1
    vpslld $2, %ymm0, %ymm16
    save 16
    vpsrldq $8, (%rdi), %xmm18
    save 18
    vpsllw $2, %ymm0, %ymm17
    save 17
    vprolq $3, %xmm0, %xmm1
    save 1
    vpsravq %xmm2, %xmm16, %xmm2
    save 2
    vpsrad $3, %ymm16, %ymm0
    save 0
    jne 2f
    cmp %rax, -96(%rsp)
    jne 2f
    mov %rsi, %rax
    ret
2:
    xor %eax, %eax
    ret
.section .note.GNU-stack,"",@progbits
