# cmp_reg(a, b, mxcsr, out) / cmp_mem: compare the 16 floats at a with the
# 16 at b (register or memory operand) under MXCSR mxcsr. out receives the
# result mask and the MXCSR afterwards.
.macro CASE name, src, insn:vararg
.text
.globl \name
.type \name, @function
\name:
    sub $8, %rsp
    mov %edx, (%rsp)
    vmovups (%rdi), %zmm18
    vmovups (\src), %zmm20
    kxnorw %k0, %k0, %k3
    ldmxcsr (%rsp)
    \insn
    stmxcsr 4(%rsp)
    kmovw %k3, %eax
    mov %eax, (%rcx)
    mov 4(%rsp), %eax
    mov %eax, 4(%rcx)
    movl $0x1f80, (%rsp)
    ldmxcsr (%rsp)
    add $8, %rsp
    ret
.endm

CASE cmp_ps_reg, %rsi, vcmpps $1, %zmm20, %zmm18, %k3{%k3}
CASE cmp_ps_mem, %rdi, vcmpps $1, (%rsi), %zmm18, %k3
CASE cmp_pd_reg, %rsi, vcmppd $1, %zmm20, %zmm18, %k3{%k3}
CASE cmp_pd_mem, %rdi, vcmppd $1, (%rsi), %zmm18, %k3
.section .note.GNU-stack,"",@progbits
