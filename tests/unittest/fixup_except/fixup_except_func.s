.text
/* uint32_t fix_<type>_<width>_<imm>(const void *table, const void *src, const void *dst,
 *                 uint32_t mxcsr, void *out)
 * Loads the table into ZMM3, the source into ZMM2, the destination into ZMM1
 * and the pattern into XMM4-XMM15, runs one VFIXUPIMM under the given MXCSR
 * at fix_..._at, stores ZMM1 to out, and returns the MXCSR afterwards. */
.macro case t, w, imm
.globl fix_\t\()_\w\()_\imm, fix_\t\()_\w\()_\imm\()_at
fix_\t\()_\w\()_\imm:
    sub $8, %rsp
    mov %ecx, (%rsp)
    vmovdqu64 (%rdi), %zmm3
    vmovdqu64 (%rsi), %zmm2
    vmovdqu64 (%rdx), %zmm1
    .irp k, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
    vmovdqu pattern+16*\k(%rip), %xmm\k
    .endr
    ldmxcsr (%rsp)
fix_\t\()_\w\()_\imm\()_at:
    vfixupimm\t $\imm, %\w\()mm3, %\w\()mm2, %\w\()mm1
    stmxcsr (%rsp)
    vmovdqu64 %zmm1, (%r8)
    mov (%rsp), %eax
    add $8, %rsp
    vzeroupper
    ret
.endm
.irp imm, 1, 2, 3, 9
.irp t, ps, pd
.irp w, x, y, z
case \t, \w, \imm
.endr
.endr
case ss, x, \imm
case sd, x, \imm
.endr
.section .note.GNU-stack,"",@progbits
