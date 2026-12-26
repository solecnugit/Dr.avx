    .text
    /* void load_aligned(const void *p): faults unless p is 64-byte aligned. */
    .globl load_aligned
    .type load_aligned, @function
load_aligned:
    vmovdqa64 (%rdi), %zmm0
    ret

    /* void store_zmm(void *p) */
    .globl store_zmm
    .type store_zmm, @function
store_zmm:
    vpternlogd $0xff, %zmm1, %zmm1, %zmm1
    vmovdqu64 %zmm1, (%rdi)
    ret

    .section .note.GNU-stack,"",@progbits
