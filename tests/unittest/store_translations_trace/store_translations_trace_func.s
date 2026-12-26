.text
# void hot_add(uint64_t *dst, const uint64_t *a, const uint64_t *b, long n)
# dst[i] = a[i] + b[i] for n blocks of 8 qwords. The loop runs long enough
# to become a trace; hot_add_fault is the load that can hit a guard page.
.globl hot_add
.type hot_add, @function
.globl hot_add_fault
hot_add:
1:
    vmovdqu64 (%rsi), %zmm1
hot_add_fault:
    vpaddq (%rdx), %zmm1, %zmm1
    vmovdqu64 %zmm1, (%rdi)
    add $64, %rsi
    add $64, %rdx
    add $64, %rdi
    dec %rcx
    jnz 1b
    vzeroupper
    ret
.section .note.GNU-stack,"",@progbits
