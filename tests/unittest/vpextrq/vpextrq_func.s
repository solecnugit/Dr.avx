.text
.globl extract
.type extract, @function
extract:
    mov %rsi, %r8
    vmovdqu64 (%rdi), %ymm22
    vmovdqu 32(%rdi), %ymm5
    vpmullq %ymm5, %ymm22, %ymm29
    vmovdqu 64(%rdi), %ymm10
    vmovq %xmm29, (%r8)
    vpextrq $1, %xmm29, 64(%r8)
    vextracti64x2 $1, %ymm29, %xmm29
    vmovq %xmm29, 128(%r8)
    vpextrq $1, %xmm29, 192(%r8)
    vmovdqu %ymm10, 32(%r8)
    ret

.globl narrow
.type narrow, @function
narrow:
    vmovdqu64 (%rdi), %ymm31
    vpextrb $10, %xmm31, 1(%rsi)
    vpextrw $7, %xmm31, 2(%rsi)
    vpextrd $2, %xmm31, 4(%rsi)
    vpextrq $0, %xmm31, %rax
    mov %rax, 8(%rsi)
    vpextrw $1, %xmm31, %ecx
    mov %rcx, 16(%rsi)
    vpextrb $2, %xmm31, %ecx
    mov %rcx, 24(%rsi)
    vpextrd $3, %xmm31, %ecx
    mov %rcx, 32(%rsi)
    ret
.section .note.GNU-stack,"",@progbits
