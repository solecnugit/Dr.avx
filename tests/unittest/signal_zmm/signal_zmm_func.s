    .text
    /* void set_state(const void *pattern): ZMM1 and ZMM17 = pattern, K1 = its
     * first 8 bytes, and ZMM2 = pattern with bits 511:256 zeroed by VEX. */
    .globl set_state
    .type set_state, @function
set_state:
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rdi), %zmm17
    vmovdqu64 (%rdi), %zmm2
    vmovdqu (%rdi), %ymm2
    kmovq (%rdi), %k1
    ret

    /* void get_state(void *out): out = ZMM1, ZMM2, ZMM17 (64 bytes each), K1. */
    .globl get_state
    .type get_state, @function
get_state:
    vmovdqu64 %zmm1, (%rdi)
    vmovdqu64 %zmm2, 64(%rdi)
    vmovdqu64 %zmm17, 128(%rdi)
    kmovq %k1, 192(%rdi)
    ret

    /* void clobber_state(const void *pattern): every register get_state reads. */
    .globl clobber_state
    .type clobber_state, @function
clobber_state:
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm17
    kmovq (%rdi), %k1
    ret

    .section .note.GNU-stack,"",@progbits
