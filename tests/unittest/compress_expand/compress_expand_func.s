.text
.globl compress_expand_func
.type compress_expand_func, @function
compress_expand_func:
    kmovq %rdx, %k4
    vmovdqu64 (%rdi), %zmm31
    .macro pair vl, pack, unpack
        vmovdqu64 (%rsi), %zmm3
        \pack %\vl\()31, %\vl\()3{%k4}
        vmovdqu64 %zmm3, (%rcx)
        \pack %\vl\()31, 64(%rcx){%k4}
        vmovdqu64 (%rdi), %zmm21
        \pack %\vl\()21, %\vl\()21{%k4}{z}
        vmovdqu64 %zmm21, 128(%rcx)
        vmovdqu64 (%rsi), %zmm19
        \unpack %\vl\()31, %\vl\()19{%k4}
        vmovdqu64 %zmm19, 192(%rcx)
        \unpack (%rdi), %\vl\()4{%k4}{z}
        vmovdqu64 %zmm4, 256(%rcx)
        vmovdqu64 (%rdi), %zmm5
        \unpack %\vl\()5, %\vl\()5{%k4}{z}
        vmovdqu64 %zmm5, 320(%rcx)
        add $384, %rcx
        jmp 1f
1:
    .endm
    .irp vl, xmm, ymm, zmm
        pair \vl, vpcompressd, vpexpandd
        pair \vl, vpcompressq, vpexpandq
        pair \vl, vcompressps, vexpandps
        pair \vl, vcompresspd, vexpandpd
    .endr
    ret
# expand_source(src, k, out): an XMM or YMM expand from a register must
# leave all 512 bits of its source alone. Stores the source after each.
.globl expand_source
.type expand_source, @function
expand_source:
    kmovq %rsi, %k4
    .macro source op, vl
        vmovdqu64 (%rdi), %zmm5
        \op %\vl\()5, %\vl\()6{%k4}
        vmovdqu64 %zmm5, (%rdx)
        vmovdqu64 (%rdi), %zmm15
        \op %\vl\()15, %\vl\()2
        vmovdqu64 %zmm15, 64(%rdx)
        add $128, %rdx
    .endm
    .irp op, vpexpandd, vpexpandq, vexpandps, vexpandpd
        source \op, xmm
        source \op, ymm
    .endr
    ret
.globl compress_expand_guard
.type compress_expand_guard, @function
compress_expand_guard:
    kmovq %rsi, %k1
    vpcompressd %zmm31, (%rdi){%k1}
    vpexpandd (%rdi), %zmm30{%k1}
    ret
.section .note.GNU-stack,"",@progbits
