# Mask, compare and blend forms that SPEC CPU2017 binaries contain, in the operand shapes the
# compilers emit: SIB and displacement, RIP-relative, ymm16-31, and k0 as data.
# rdi = fa, rsi = fb, rdx = masks[8], rcx = out (32-byte slots).
.macro out r
    vmovdqu %\r, (%rcx)
    add $32, %rcx
.endm
.macro outz r
    vmovdqu64 %\r, (%rcx)
    add $32, %rcx
.endm
.macro outk k
    kmovq %\k, (%rcx)
    add $32, %rcx
.endm
.macro masks
    kmovq 0(%rdx), %k0
    kmovq 8(%rdx), %k1
    kmovq 16(%rdx), %k2
    kmovq 24(%rdx), %k3
    kmovq 32(%rdx), %k4
    kmovq 40(%rdx), %k5
    kmovq 48(%rdx), %k6
    kmovq 56(%rdx), %k7
.endm
.macro ones r
    vpcmpeqd %\r, %\r, %\r
.endm

.text
.globl mask_forms_func
.type mask_forms_func, @function
mask_forms_func:
    masks
    mov $8, %eax
    vmovdqu (%rdi), %ymm3
    vmovdqu (%rsi), %ymm4
    # Unmasked moves.
    vmovdqu8 (%rdi,%rax,1), %ymm1
    out ymm1
    ones ymm1
    vmovdqu8 -0x8(%rsi,%rax,2), %xmm1
    out ymm1
    vmovdqu16 (%rdi), %ymm2
    out ymm2
    ones ymm15
    vmovdqu16 0x10(%rsi), %xmm15
    out ymm15
    vmovdqu16 0x2(%rdi), %ymm20
    outz ymm20
    vmovdqu16 %ymm4, -0x10(%rcx,%rax,2)
    add $32, %rcx
    vmovdqu8 %ymm3, -0x8(%rcx,%rax,1)
    add $32, %rcx
    ones ymm2
    vmovdqu64 fb+0x20(%rip), %xmm2
    out ymm2
    vmovdqu64 fa+0x20(%rip), %ymm5
    out ymm5
    vmovdqu16 fb+0x6(%rip), %ymm6
    out ymm6
    ones ymm7
    vmovdqu8 fa+0x11(%rip), %xmm7
    out ymm7
    vmovdqu32 %ymm3, scratch(%rip)
    vmovdqu scratch(%rip), %ymm8
    out ymm8
    vmovdqu64 %ymm4, scratch(%rip)
    vmovdqu scratch(%rip), %ymm8
    out ymm8
    vmovdqu8 %ymm6, scratch(%rip)
    vmovdqu scratch(%rip), %ymm8
    out ymm8
    vmovdqa64 %ymm5, %ymm17
    vmovdqa64 %ymm17, %ymm16
    outz ymm16
    # Masked moves.
    vmovdqu %ymm3, scratch+2(%rip)
    vmovdqu16 %ymm4, scratch+2(%rip){%k1}
    vmovdqu scratch+2(%rip), %ymm8
    out ymm8
    vmovdqa %ymm3, %ymm9
    vmovdqa32 %ymm4, %ymm9{%k2}{z}
    out ymm9
    vmovdqa %ymm3, %ymm9
    vmovdqa32 %ymm4, %ymm9{%k3}
    out ymm9
    vmovdqa %ymm3, %ymm9
    vmovdqa64 %ymm4, %ymm9{%k4}
    out ymm9
    vmovdqa %ymm4, %ymm9
    vmovdqa64 %ymm9, %ymm9{%k5}{z}
    out ymm9
    vmovdqu64 (%rdi), %ymm30
    vmovdqa64 %ymm4, %ymm30{%k6}{z}
    outz ymm30
    ones ymm10
    vmovdqa32 fb(%rip), %ymm10{%k7}{z}
    out ymm10
    vmovdqa %ymm3, %ymm11
    vmovdqu64 -0x8(%rsi,%rax,1), %ymm11{%k1}
    out ymm11
    vmovdqu64 (%rdi), %ymm31
    vmovdqu64 0x8(%rsi), %ymm31{%k2}
    outz ymm31
    # Compares; an unmasked compare must ignore k0.
    vpcmpd $4, %ymm4, %ymm3, %k1
    outk k1
    vpcmpq $4, %ymm4, %ymm3, %k2
    outk k2
    vpcmpq $4, %ymm4, %ymm3, %k3{%k3}
    outk k3
    vpcmpw $0, %ymm4, %ymm3, %k4
    outk k4
    vpcmpw $4, %ymm4, %ymm3, %k5
    outk k5
    vpcmpb $0, %ymm4, %ymm3, %k6
    outk k6
    vpcmpb $4, %ymm4, %ymm3, %k7
    outk k7
    vpcmpuw $2, %ymm4, %ymm3, %k0
    outk k0
    vpcmpuw $2, %ymm3, %ymm4, %k1
    outk k1
    masks
    vpcmpd $4, %ymm4, %ymm3, %k0{%k2}
    outk k0
    vpcmpd $0, fb(%rip), %ymm3, %k0
    outk k0
    vpcmpd $0, fb(%rip), %ymm3, %k1
    outk k1
    vpcmpb $0, fb+0x20(%rip), %ymm5, %k0
    outk k0
    vpcmpb $0, fb+0x20(%rip), %ymm5, %k3
    outk k3
    vpcmpd $6, fb(%rip), %ymm3, %k1{%k7}
    outk k1
    vpcmpuq $5, (%rsi,%rax,1), %ymm3, %k1
    outk k1
    vmovdqu64 (%rdi), %ymm30
    vpcmpd $0, %ymm4, %ymm30, %k6
    outk k6
    vpcmpd $4, %ymm4, %ymm30, %k0
    outk k0
    # Byte and dword k-register operations, with k0 as data.
    masks
    kshiftrd $16, %k1, %k2
    outk k2
    kshiftlb $4, %k0, %k0
    outk k0
    korb %k0, %k1, %k1
    outk k1
    kandb %k4, %k1, %k1
    outk k1
    kmovb kbyte(%rip), %k1
    outk k1
    kshiftrb $4, %k0, %k1
    outk k1
    vzeroupper
    ret
.section .note.GNU-stack,"",@progbits
