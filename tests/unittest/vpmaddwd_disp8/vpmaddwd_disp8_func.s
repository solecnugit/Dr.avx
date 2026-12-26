.text
# Each function: void f(int32_t *out, const int16_t *a, const int16_t *base, uint64_t k)
# loads a into the first source, keeps out's old value in the destination for
# merge masking, and runs one EVEX vpmaddwd whose memory operand uses a
# compressed disp8 (one vector length past base).

.globl madd_z
.type madd_z, @function
madd_z:
    vmovdqu64 (%rsi), %zmm2
    vpmaddwd 0x40(%rdx), %zmm2, %zmm1
    vmovdqu64 %zmm1, (%rdi)
    vzeroupper
    ret

.globl madd_z_merge
.type madd_z_merge, @function
madd_z_merge:
    kmovq %rcx, %k1
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rsi), %zmm2
    vpmaddwd 0x40(%rdx), %zmm2, %zmm1{%k1}
    vmovdqu64 %zmm1, (%rdi)
    vzeroupper
    ret

.globl madd_y_hi
.type madd_y_hi, @function
madd_y_hi:
    vmovdqu64 (%rsi), %ymm18
    vpmaddwd 0x20(%rdx), %ymm18, %ymm17
    vmovdqu64 %ymm17, (%rdi)
    vzeroupper
    ret

.globl madd_x_zero
.type madd_x_zero, @function
madd_x_zero:
    kmovq %rcx, %k2
    vmovdqu64 (%rdi), %xmm3
    vmovdqu64 (%rsi), %xmm4
    vpmaddwd 0x10(%rdx), %xmm4, %xmm3{%k2}{z}
    vmovdqu64 %xmm3, (%rdi)
    vzeroupper
    ret
.section .note.GNU-stack,"",@progbits
