.text
.macro record
    pushfq
    pop %rax
    mov %eax, (%rdx)
    vstmxcsr 4(%rdx)
    vldmxcsr -16(%rsp)
    add $8, %rdx
.endm
.globl compare
.type compare, @function
compare:
    vstmxcsr -16(%rsp)
    vmovq (%rdi), %xmm27
    vmovq (%rsi), %xmm23
    vucomiss (%rsi), %xmm27
    record
    vucomisd (%rsi), %xmm27
    record
    vcomiss %xmm23, %xmm27
    record
    vcomisd %xmm23, %xmm27
    record
    vucomiss {sae}, %xmm23, %xmm27
    record
    vucomisd {sae}, %xmm23, %xmm27
    record
    vcomiss {sae}, %xmm23, %xmm27
    record
    vcomisd {sae}, %xmm23, %xmm27
    record
    ret
.section .note.GNU-stack,"",@progbits
