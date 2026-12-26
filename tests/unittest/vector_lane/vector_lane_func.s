.text
.macro lane type, small, big, i
    vmovdqu64 (%rdi), %zmm11
    vmovdqu64 64(%rdi), %zmm30
    vinsert\type $\i, %\small\()30, %\big\()11, %\big\()30{%k2}
    vmovdqu64 %zmm30, (%rsi)
    vinsert\type $\i, 64(%rdi), %\big\()11, %\big\()11{%k2}{z}
    vmovdqu64 %zmm11, 64(%rsi)
    vmovdqu64 (%rdi), %zmm31
    vextract\type $\i, %\big\()31, %\small\()31{%k2}{z}
    vmovdqu64 %zmm31, 128(%rsi)
    vmovdqu64 (%rdi), %zmm10
    vextract\type $\i, %\big\()10, 192(%rsi){%k2}
    vextract\type $\i, %\big\()10, %\small\()10{%k2}
    vmovdqu64 %zmm10, 256(%rsi)
    add $320, %rsi
.endm
.globl vector_lane
.type vector_lane, @function
vector_lane:
    kmovw %edx, %k2
    .irp type, f32x4, i32x4, f64x2, i64x2
        lane \type, xmm, ymm, 3
        lane \type, xmm, zmm, 2
        lane \type, xmm, zmm, 3
    .endr
    .irp type, f32x8, i32x8, f64x4, i64x4
        lane \type, ymm, zmm, 3
    .endr
    ret
.section .note.GNU-stack,"",@progbits
