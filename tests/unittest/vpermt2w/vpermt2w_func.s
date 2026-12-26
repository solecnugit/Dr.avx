.text
.macro begin name, dst, old, other, input
.globl \name
.type \name, @function
\name:
    vmovdqu64 (\old), \dst
    vmovdqu64 (\input), \other
    vmovdqu64 (%rsi), %zmm3
    kmovd %r8d, %k1
    movq $0x1234, -64(%rsp)
    stc
.endm

.macro finish dst
    setnc %al
    cmpq $0x1234, -64(%rsp)
    setne %dl
    orb %dl, %al
    movzbl %al, %eax
    vmovdqu64 \dst, (%rcx)
    ret
.endm

begin t256, %zmm0, %rdi, %zmm1, %rdx
    vpermt2w %ymm3, %ymm1, %ymm0
finish %zmm0

begin i256, %zmm18, %rdx, %zmm1, %rdi
    vpermi2w (%rsi), %ymm1, %ymm18{%k1}
finish %zmm18

begin t128, %zmm0, %rdi, %zmm21, %rdx
    vpermt2w (%rsi), %xmm21, %xmm0{%k1}
finish %zmm0

begin i128, %zmm17, %rdx, %zmm1, %rdi
    vpermi2w %xmm3, %xmm1, %xmm17{%k1}{z}
finish %zmm17

begin t512, %zmm31, %rdi, %zmm1, %rdx
    vpermt2w %zmm3, %zmm1, %zmm31{%k1}{z}
finish %zmm31

begin i512, %zmm0, %rdx, %zmm20, %rdi
    vpermi2w (%rsi), %zmm20, %zmm0{%k1}
finish %zmm0

begin alias256, %zmm0, %rdi, %zmm1, %rdx
    vpermt2w %ymm0, %ymm1, %ymm0
finish %zmm0

begin direct128, %zmm15, %rdx, %zmm20, %rdi
    vpermi2w %xmm3, %xmm20, %xmm15
finish %zmm15

.section .note.GNU-stack,"",@progbits
