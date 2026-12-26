# Each case loads known values into RAX, RBX, RCX, RDX, RSI, R8-R11, the
# arithmetic flags and YMM0-YMM15, then runs one instruction on (%rdi)
# with mask %rsi in k3. The instruction faults; the handler checks that
# the signal context still holds exactly those values.
.macro CASE name, insn:vararg
    PAIR \name, nofirst, \insn
.endm
# A pair first runs a rewritten instruction on ZMM19 or k4, which the handler
# does not check. The rewriter can keep a scratch YMM borrowed from that
# expansion into the faulting one's, and the context must still show the
# scratch register's program value.
.macro nofirst
.endm
.macro PAIR name, first, insn:vararg
.text
.globl \name
.type \name, @function
\name:
    push %rbx
    kmovq %rsi, %k3
    kmovq %rsi, %k2
    .irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
        vmovdqu ymm_init+32*\i(%rip), %ymm\i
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
    \first
    \insn
    pop %rbx
    ret
.endm

CASE c_ld64,    vmovdqu64 (%rdi), %zmm1
CASE c_st64,    vmovdqu64 %zmm1, (%rdi)
CASE c_ld32k,   vmovdqu32 (%rdi), %zmm1{%k3}
CASE c_st32k,   vmovdqu32 %zmm1, (%rdi){%k3}
CASE c_ld8k,    vmovdqu8 (%rdi), %zmm1{%k3}
CASE c_st8k,    vmovdqu8 %zmm1, (%rdi){%k3}
CASE c_ld16kz,  vmovdqu16 (%rdi), %zmm17{%k3}{z}
CASE c_st16k,   vmovdqu16 %zmm17, (%rdi){%k3}
CASE c_blend,   vpblendmd (%rdi), %zmm2, %zmm1{%k3}
CASE c_tern,    vpternlogd $0xff, (%rdi), %zmm1, %zmm1{%k3}
CASE c_paddd,   vpaddd (%rdi), %zmm2, %zmm1
CASE c_cvt,     vcvtdq2ps (%rdi), %zmm1
CASE c_cmp,     vpcmpd $4, (%rdi), %zmm2, %k2{%k3}
CASE c_cmpss,   vcmpss $0, (%rdi), %xmm1, %k2{%k3}
CASE c_pmovdb,  vpmovdb %zmm2, (%rdi)
CASE c_cmprs,   vpcompressd %zmm1, (%rdi){%k3}
CASE c_expand,  vpexpandd (%rdi), %zmm1{%k3}
CASE c_kst,     kmovq %k3, (%rdi)
CASE c_far,     vmovdqu64 0x7ffffffa(%rdi), %zmm1
CASE c_farst,   vmovdqu8 %zmm1, 0x7ffffffa(%rdi){%k3}

.macro add19
    vpaddd %zmm17, %zmm18, %zmm19
.endm
.macro mov19
    vmovdqu32 %zmm17, %zmm19{%k3}
.endm
.macro tern19
    vpternlogd $0x96, %zmm17, %zmm18, %zmm19
.endm
.macro cmp4
    vpcmpd $4, %zmm17, %zmm18, %k4
.endm
PAIR c_p_mov,   mov19, vmovdqu32 (%rdi), %zmm1{%k3}
PAIR c_p_tern,  tern19, vpternlogd $0xff, (%rdi), %zmm1, %zmm1{%k3}
PAIR c_p_cmp,   cmp4, vpcmpd $4, (%rdi), %zmm2, %k2{%k3}
PAIR c_p_st,    add19, vmovdqu64 %zmm1, (%rdi)
PAIR c_p_blend, tern19, vpblendmd (%rdi), %zmm2, %zmm1{%k3}

# Here the faulting instruction is the program's own, between two rewritten
# scalar operations that can share their scratch YMMs across it.
.macro mul19
    vmulsd %xmm17, %xmm18, %xmm19
.endm
.macro fma19
    vfmadd231sd %xmm17, %xmm18, %xmm19
.endm
.macro ld_mul
    movq (%rdi), %r10
    mul19
.endm
.macro ld_fma
    vmovq (%rdi), %xmm12
    fma19
.endm
PAIR c_b_mul,   mul19, ld_mul
PAIR c_b_fma,   fma19, ld_fma

# A rip-relative operand on the bad page. With the code cache out of its
# reach, DR loads the address into a spilled RAX around the instruction.
CASE c_rip_add, vpaddd rip_area+4096(%rip), %zmm2, %zmm1
CASE c_rip_ld8k, vmovdqu8 rip_area+4092(%rip), %zmm1{%k3}
CASE c_rip_cmprs, vpcompressd %zmm1, rip_area+4092(%rip){%k3}

.section .rodata
.balign 32
.globl ymm_init
ymm_init:
    .irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
        .long 0x01010101 * (\i + 1), 0x10203040 + \i, 0x55aa0000 + \i, 0x0f0f0f00 + \i
        .long 0x77000000 + \i, 0x12345678 ^ \i, 0x3c3c3c00 + \i, 0x80000000 + \i
    .endr
.bss
.balign 4096
.globl rip_area
rip_area:
    .skip 8192
.section .note.GNU-stack,"",@progbits
