.text
.globl copy_words, copy_load, copy_store, copy_exit
.type copy_words, @function
.p2align 12
copy_words:
    vmovdqu64 (%rcx), %zmm1
    xor %eax, %eax
    test %r9d, %r9d
    jz copy_load
.Lreenter:
    vmovdqu64 (%rcx), %zmm1
    xor %eax, %eax
    jmp copy_load
.p2align 5
copy_load:
    vmovdqu16 (%rdi,%rax), %ymm1
copy_store:
    vmovdqu16 %ymm1, (%rsi,%rax)
    add $32, %rax
    cmp %rdx, %rax
    jne copy_load
    test %r9d, %r9d
    jz copy_exit
    dec %r9d
    jmp .Lreenter
copy_exit:
    vmovdqu64 %zmm1, (%r8)
    ret
.p2align 12
.section .note.GNU-stack,"",@progbits
