.text
.globl insert_scalar
.type insert_scalar, @function
insert_scalar:
    vmovdqu64 (%rdi), %zmm21
    vmovdqu64 16(%rdi), %zmm30
    vmovdqu64 (%rdi), %zmm10
    mov 32(%rdi), %rax
    vinsertps $0xe1, %xmm30, %xmm21, %xmm30
    vmovdqu64 %zmm30, (%rsi)
    vinsertps $0x58, 12(%rdi), %xmm30, %xmm12
    vmovdqu64 %zmm12, 64(%rsi)
    vpinsrb $13, %eax, %xmm21, %xmm21
    vpinsrw $4, 18(%rdi), %xmm21, %xmm31
    vmovdqu64 %zmm31, 128(%rsi)
    vpinsrd $3, 12(%rdi), %xmm31, %xmm31
    vpinsrq $0, %rax, %xmm31, %xmm21
    vmovdqu64 %zmm21, 192(%rsi)
    vextractps $3, %xmm21, %eax
    mov %rax, 256(%rsi)
    vextractps $2, %xmm30, 264(%rsi)
    vmovdqu64 %zmm10, 272(%rsi)
    ret
.section .note.GNU-stack,"",@progbits
