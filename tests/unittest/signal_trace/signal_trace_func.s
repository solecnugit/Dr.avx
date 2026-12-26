.text
/* long work(const void *src, void *dst, long bytes, long reps, volatile int *stop)
 * Runs up to reps passes over bytes of src, copying each 64-byte block plus one
 * into dst under a mask, and returns the passes completed before *stop was set.
 * The inner loop is a hot trace head whose blocks dravx rewrites.
 */
.globl work
work:
    push %rbx
    xor %r9, %r9
    mov $0x5a5a, %eax
    kmovw %eax, %k1
    mov $1, %eax
    vpbroadcastd %eax, %zmm2
    vpxord %zmm3, %zmm3, %zmm3
1:
    xor %eax, %eax
2:
    vmovdqu64 (%rdi,%rax), %zmm1
    vpaddd %zmm2, %zmm1, %zmm1
    vpternlogd $0x96, %zmm2, %zmm1, %zmm3
    vmovdqu32 %zmm1, (%rsi,%rax){%k1}
    vpaddd %zmm3, %zmm2, %zmm2
    add $64, %rax
    cmp %rdx, %rax
    jb 2b
    inc %r9
    cmpl $0, (%r8)
    jne 3f
    cmp %rcx, %r9
    jb 1b
3:
    vzeroupper
    mov %r9, %rax
    pop %rbx
    ret
.section .note.GNU-stack,"",@progbits
