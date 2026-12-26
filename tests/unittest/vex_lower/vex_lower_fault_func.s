# Each case loads ZMM0-31 from zmm_init, known GPRs and flags, then runs
# instructions the rewriter lowers to VEX, the last of which faults on
# (%rdi). The signal context must hold exactly the program's registers: no
# borrowed scratch YMM, no partial result, and the upper halves the earlier
# writes zeroed.
.macro CASE name, insn:vararg
    PCASE \name, none, \insn
.endm
.macro none
.endm
.macro LOAD
    .irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
        vmovdqu64 zmm_init+64*\i(%rip), %zmm\i
    .endr
    movabs $0xa0a1a2a3a4a5a6a7, %rax
    movabs $0xb0b1b2b3b4b5b6b7, %rbx
    movabs $0xc0c1c2c3c4c5c6c7, %rcx
    movabs $0xd0d1d2d3d4d5d6d7, %rdx
    movabs $0xe0e1e2e3e4e5e6e7, %rsi
    movabs $0x8081828384858687, %r8
    movabs $0x9091929394959697, %r9
    movabs $0x1011121314151617, %r10
    movabs $0x2021222324252627, %r11
    pushq $0x8d7
    popfq
.endm
# \name runs the case; \name\()_pre stops before the faulting instruction
# and saves every ZMM register and the flags there, the context to expect.
.macro PCASE name, pre, insn:vararg
    QCASE \name, \pre, none, \insn
.endm
.macro QCASE name, pre, post, insn:vararg
.text
.globl \name
.type \name, @function
\name:
    push %rbx
    LOAD
    \pre
    \insn
    \post
    pop %rbx
    ret
.globl \name\()_pre
\name\()_pre:
    push %rbx
    LOAD
    \pre
    .irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
        vmovdqu64 %zmm\i, expect+64*\i(%rip)
    .endr
    pushfq
    popq expect_flags(%rip)
    pop %rbx
    ret
.endm

CASE f_vvvv_hi,  vaddsd (%rdi), %xmm20, %xmm26
CASE f_low,      {evex} vaddsd (%rdi), %xmm2, %xmm3
CASE f_low_hi,   vmulsd (%rdi), %xmm21, %xmm1
CASE f_fma,      vfmadd231sd (%rdi), %xmm17, %xmm18
CASE f_fma_low,  vfnmadd132sd (%rdi), %xmm17, %xmm12
CASE f_ld_hi,    vmovsd (%rdi), %xmm23
CASE f_st_hi,    vmovsd %xmm21, (%rdi)
CASE f_ld_ymm,   vmovups (%rdi), %ymm20
CASE f_st_ymm,   vmovups %ymm20, (%rdi)
CASE f_comis,    vcomisd (%rdi), %xmm21
CASE f_packed,   vaddpd (%rdi), %ymm20, %ymm1
# A preceding lowering can leave its scratch borrowed into the faulting one.
.macro add19
    vaddsd %xmm17, %xmm18, %xmm19
.endm
.macro sub11
    vsubsd %xmm22, %xmm11, %xmm11
.endm
PCASE f_pair,     add19, vmulsd (%rdi), %xmm20, %xmm24
PCASE f_pair_low, sub11, vdivsd (%rdi), %xmm23, %xmm10
# Markers: a VEX and an EVEX write before the fault zero their upper halves;
# the faulting write must not.
.macro marks
    vmovaps %xmm3, %xmm3
    vaddsd %xmm21, %xmm5, %xmm1
.endm
.macro marks_hi
    vaddsd %xmm21, %xmm5, %xmm1
    vaddsd %xmm2, %xmm4, %xmm16
.endm
PCASE f_marks,    marks, {evex} vaddsd (%rdi), %xmm6, %xmm7
# A scratch YMM stays borrowed across instructions that were not rewritten,
# so a fault in one of them must still show its program value.
.macro carry
    vaddsd %xmm17, %xmm18, %xmm19
    lea 8(%rcx), %r12
.endm
.macro mul22
    vmulsd %xmm20, %xmm21, %xmm22
.endm
.macro sub25
    vsubsd %xmm23, %xmm24, %xmm25
.endm
.macro fma28
    vfmadd231sd %xmm26, %xmm27, %xmm28
.endm
QCASE f_carry_gpr, carry, mul22, mov (%rdi), %r12d
QCASE f_carry_vex, carry, sub25, vmovsd (%rdi), %xmm2
QCASE f_carry_st,  carry, fma28, vmovss %xmm3, (%rdi)
# A program use of YMM10 right after a lowering moves the borrow to another
# scratch, which then stays borrowed across that use and the fault.
.macro temp
    vaddsd %xmm17, %xmm18, %xmm19
    vaddsd %xmm1, %xmm10, %xmm10
.endm
QCASE f_temp,      temp, sub25, vmovsd (%rdi), %xmm2
PCASE f_marks_hi, marks_hi, vmovsd (%rdi), %xmm2
# The faulting write overwrites the scratch without reading it, so the
# restore before it is dropped: the scratch still holds XMM19's copy.
PCASE f_dead,     add19, vmulsd (%rdi), %xmm2, %xmm24
# The scratch already holds XMM25 from the write two instructions back, so
# the faulting instruction does not reload it.
.macro reload
    vmulsd %xmm2, %xmm20, %xmm25
    vmulsd zmm_init(%rip), %xmm25, %xmm0
.endm
PCASE f_reload,   reload, vmulsd (%rdi), %xmm25, %xmm8

.bss
.balign 64
.globl expect, expect_flags
expect: .skip 64 * 32
expect_flags: .skip 8
.section .rodata
.balign 64
.globl zmm_init
zmm_init:
    .irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
        .quad 0x4000000000000000 + 0x0001000000000000 * \i, 0xc008000000000000 + 0x0000300000000000 * \i
        .quad 0x3ff0000000000000 + 0x0000110000000000 * \i, 0x4024000000000000 - 0x0000020000000000 * \i
        .quad 0xc030000000000000 + 0x0000500000000000 * \i, 0x3fc0000000000000 + 0x0000070000000000 * \i
        .quad 0x4050000000000000 + 0x0000008000000000 * \i, 0xbff8000000000000 + 0x0000090000000000 * \i
    .endr
