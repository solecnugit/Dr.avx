.text
.globl vcmp_func
.type vcmp_func, @function
vcmp_func:
    vmovdqu64 (%rdi), %zmm26
    vmovdqu64 (%rsi), %zmm0
    vmovdqu64 (%rsi), %zmm19
    kmovq %rdx, %k3
    .set imm, 0
    .rept 32
        vcmpps $imm, (%rdi){1to16}, %zmm26, %k0{%k3}
        kmovq %k0, (%rcx)
        vcmppd $imm, (%rsi), %ymm0, %k2
        kmovq %k2, 8(%rcx)
        vcmpss $imm, %xmm26, %xmm26, %k1{%k3}
        kmovq %k1, 16(%rcx)
        vcmpsd $imm, (%rsi), %xmm19, %k1
        kmovq %k1, 24(%rcx)
        vcmppd $imm, {sae}, %zmm19, %zmm0, %k6
        kmovq %k6, 32(%rcx)
        add $40, %rcx
        .set imm, imm+1
        jmp 1f
1:
    .endr
    ret
.globl vcmp_guard
.type vcmp_guard, @function
vcmp_guard:
    vmovdqu64 (%rsi), %zmm29
    mov $2, %eax
    kmovq %rax, %k7
    vcmpss $0, (%rdi), %xmm29, %k5{%k7}
    vcmppd $1, {sae}, %zmm29, %zmm29, %k6
    vcmppd $1, %zmm29, %zmm29, %k7{%k7}
    kmovq %k5, %rax
    ret
.section .note.GNU-stack,"",@progbits
