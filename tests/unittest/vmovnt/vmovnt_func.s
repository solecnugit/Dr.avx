.text
.globl stream
.type stream, @function
stream:
    vmovdqu64 64(%rdi), %zmm25
    vmovntdq %zmm25, (%rsi)
    vmovntpd %zmm25, 64(%rsi)
    vmovntps %zmm25, 128(%rsi)
    vmovntps %ymm25, 192(%rsi)
    vmovntdq %xmm25, 256(%rsi)
    sfence
    vmovntdqa 64(%rdi), %zmm3
    vmovdqu64 %zmm3, 320(%rsi)
    vmovntdqa 64(%rdi), %ymm25
    vmovdqu64 %zmm25, 384(%rsi)
    vmovntdqa 64(%rdi), %xmm25
    vmovdqu64 %zmm25, 448(%rsi)
    ret

.macro probe op, vl
.globl \op\()_\vl
.type \op\()_\vl, @function
\op\()_\vl:
    vpxord %zmm24, %zmm24, %zmm24
    mov %rdi, %rax
    stc
.globl \op\()_\vl\()_pc
\op\()_\vl\()_pc:
    .ifc \op,vmovntdqa
        \op (%rax), %\vl\()24
    .else
        \op %\vl\()24, (%rax)
        sfence
    .endif
    setnc %al
    movzbl %al, %eax
    ret
.endm
.irp op, vmovntdqa, vmovntdq, vmovntps, vmovntpd
    .irp vl, xmm, ymm, zmm
        probe \op, \vl
    .endr
.endr
.section .note.GNU-stack,"",@progbits
