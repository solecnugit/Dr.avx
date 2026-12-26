.text
.globl vpcmp_func
.type vpcmp_func, @function
vpcmp_func:
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rsi), %zmm1
    vmovdqu64 (%rsi), %zmm30
    kmovq %rdx, %k2
    .irp vl, xmm, ymm, zmm
        .irp w, b, w, d, q
            .irp pred, 0, 1, 2, 3, 4, 5, 6, 7
                vpcmp\w $\pred, %\vl\()1, %\vl\()0, %k0
                kmovq %k0, (%rcx)
                kmovq %k2, %k1
                vpcmpu\w $\pred, %\vl\()30, %\vl\()0, %k1{%k1}
                kmovq %k1, 8(%rcx)
                vpcmp\w $\pred, %\vl\()1, %\vl\()0, %k3{%k2}
                kmovq %k3, 16(%rcx)
                add $24, %rcx
            .endr
            vpcmpeq\w (%rsi), %\vl\()0, %k4{%k2}
            kmovq %k4, (%rcx)
            vpcmpgt\w %\vl\()0, %\vl\()30, %k4
            kmovq %k4, 8(%rcx)
            vptestm\w (%rsi), %\vl\()0, %k4
            kmovq %k4, 16(%rcx)
            vptestnm\w %\vl\()1, %\vl\()0, %k4{%k2}
            kmovq %k4, 24(%rcx)
            add $32, %rcx
        .endr
    .endr
    vpcmpud $6, ones(%rip), %ymm0, %k0
    kmovq %k0, (%rcx)
    vpcmpuq $1, (%rsi){1to8}, %zmm0, %k0{%k2}
    kmovq %k0, 8(%rcx)
    # An unmasked compare must ignore the data in k0.
    xor %eax, %eax
    kmovq %rax, %k0
    vmovdqu32 costs(%rip), %ymm16
    vpxor %ymm5, %ymm5, %ymm5
    vpcmpneqw %ymm5, %ymm16, %k1
    kmovq %k1, 16(%rcx)
    ret
.globl vpcmp_guard
.type vpcmp_guard, @function
vpcmp_guard:
    kmovq %rsi, %k2
    vpxor %xmm0, %xmm0, %xmm0
    vpcmpb $0, (%rdi), %ymm0, %k1{%k2}
    kmovq %k1, %rax
    ret
.section .rodata
ones: .fill 8, 4, 1
costs: .fill 10, 2, 1
       .fill 6, 2, 0
.section .note.GNU-stack,"",@progbits
