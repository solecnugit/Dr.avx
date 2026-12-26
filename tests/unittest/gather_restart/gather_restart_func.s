.text
/* void gather_<form>(const int64_t idx[8], const void *base, uint32_t dst[8], unsigned mask)
 * Gathers eight dwords through a 512-bit qword index into a merge-masked YMM
 * destination and stores the destination back to dst. */
.macro gather name, insn, reg, load, store
.globl \name
\name:
    vmovdqu64 (%rdi), %zmm2
    \load (%rdx), %\reg
    kmovw %ecx, %k1
    \insn (%rsi,%zmm2,4), %\reg{%k1}
    \store %\reg, (%rdx)
    vzeroupper
    ret
.endm
gather gather_qd_lo, vpgatherqd, ymm1, vmovdqu, vmovdqu
gather gather_qps_lo, vgatherqps, ymm3, vmovdqu, vmovdqu
gather gather_qd_hi, vpgatherqd, ymm17, vmovdqu32, vmovdqu32
.section .note.GNU-stack,"",@progbits
