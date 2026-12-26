.text
/* uint32_t <name>(const void *src, uint32_t mxcsr, void *out)
 * Runs one instruction under the given MXCSR, stores ZMM1 to out, and returns
 * the MXCSR afterwards. */
.macro case name, insn, load=0
.globl \name
\name:
    sub $8, %rsp
    mov %esi, (%rsp)
    vpxord %zmm1, %zmm1, %zmm1
    .if \load
    vmovdqu64 (%rdi), %zmm2
    .endif
    ldmxcsr (%rsp)
    \insn
    stmxcsr (%rsp)
    vmovdqu64 %zmm1, (%rdx)
    mov (%rsp), %eax
    add $8, %rsp
    vzeroupper
    ret
.endm
case reduceps_mem, "vreduceps $0x0, (%rdi), %zmm1"
case reducepd_mem, "vreducepd $0x0, (%rdi), %zmm1"
case rcp14ps_mem, "vrcp14ps (%rdi), %zmm1"
case rsqrt14pd_mem, "vrsqrt14pd (%rdi), %zmm1"
case reduceps_reg, "vreduceps $0x0, %zmm2, %zmm1", 1
.section .note.GNU-stack,"",@progbits
