.text
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.macro check op, count, mem
    vmovdqu64 (%rdi), %zmm26
    \op %zmm26, %zmm26{%k1}
    save
    \op (\mem), %zmm26{%k1}{z}
    save
    \op 8(\mem){1to\count}, %zmm26{%k1}
    save
    \op %ymm1, %ymm26{%k1}
    save
    \op %xmm20, %xmm26
    save
    jmp 1f
1:
.endm
.globl conflict_ops
.type conflict_ops, @function
conflict_ops:
    kmovw %edx, %k1
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rdi), %zmm20
    check vpconflictd,16,%rdi
    check vpconflictq,8,%rdi
    check vplzcntd,16,%rcx
    check vplzcntq,8,%rcx
    ret
.section .note.GNU-stack,"",@progbits
