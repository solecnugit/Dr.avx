.text
.macro probe op, vl, form, store, masked
.globl \op\()_\vl\()_\form
.type \op\()_\vl\()_\form, @function
\op\()_\vl\()_\form:
    kmovq %rsi, %k3
    vpxor %xmm0, %xmm0, %xmm0
    vmovdqu64 %zmm0, %zmm20
    mov %rdi, %rax
    stc
.globl \op\()_\vl\()_\form\()_pc
\op\()_\vl\()_\form\()_pc:
    .if \store
        .if \masked
            \op %\vl\()20, (%rax){%k3}
        .else
            \op %\vl\()20, (%rax)
        .endif
    .else
        .if \masked
            \op (%rax), %\vl\()20{%k3}{z}
        .else
            \op (%rax), %\vl\()20
        .endif
    .endif
    setnc %al
    movzbl %al, %eax
    ret
.endm
.irp op, vmovaps, vmovapd, vmovdqa32, vmovdqa64
    .irp vl, xmm, ymm, zmm
        probe \op, \vl, load, 0, 1
        probe \op, \vl, store, 1, 1
        probe \op, \vl, plain_load, 0, 0
        probe \op, \vl, plain_store, 1, 0
    .endr
.endr
.section .note.GNU-stack,"",@progbits
