.text
.globl qwords
.type qwords, @function
qwords:
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 64(%rdi), %zmm5
    kmovw %edx, %k2
    mov %rdi, -96(%rsp)
    vpmullq %ymm5, %ymm22, %ymm29
    mov -96(%rsp), %rax
    mov %rax, (%r8)
    mov %rdi, -96(%rsp)
    vpandq %ymm5, %ymm29, %ymm20
    mov -96(%rsp), %rax
    mov %rax, 8(%r8)
    vmovdqu64 %zmm29, (%rsi)
    vmovdqu64 %zmm20, 64(%rsi)
    cmp %rdi, (%r8)
    jne done
    cmp %rdi, 8(%r8)
    jne done
    add $128, %rsi
    .macro masked op, vl
        vmovdqu64 (%rdi), %zmm14
        \op %\vl\()22, %\vl\()5, %\vl\()14{%k2}
        vmovdqu64 %zmm14, (%rsi)
        \op (%rcx), %\vl\()22, %\vl\()31{%k2}{z}
        vmovdqu64 %zmm31, 64(%rsi)
        add $128, %rsi
    .endm
    .irp op, vpmullq, vpandq
        masked \op, xmm
        masked \op, ymm
        masked \op, zmm
        vmovdqu64 (%rdi), %zmm30
        \op (%rcx){1to8}, %zmm30, %zmm30{%k2}
        vmovdqu64 %zmm30, (%rsi)
        add $64, %rsi
    .endr
done:
    ret
.section .note.GNU-stack,"",@progbits
