.text
.globl unpack_sum
.type unpack_sum, @function
unpack_sum:
    vxorpd %xmm1, %xmm1, %xmm1
.Lsum:
    movzwl (%rdi), %edx
    vcvtusi2sd %edx, %xmm0, %xmm0
    vaddsd %xmm0, %xmm1, %xmm1
    add $2, %rdi
    dec %esi
    jne .Lsum
    vmovapd %xmm1, %xmm0
    ret

.globl alias_conversions
.type alias_conversions, @function
alias_conversions:
    push %r12
    mov $-1, %r12
    mov %edi, %eax
    vcvtusi2sd %eax, %xmm0, %xmm0
    vmovsd %xmm0, (%rsi)
    vcvttsd2usi %xmm0, %r12
    mov %r12, %rax
    pop %r12
    ret

.globl from_int
.type from_int, @function
from_int:
    vmovdqu64 (%rsi), %zmm19
    mov %rdi, -8(%rsp)
    cmp %rdi, %rdi
    vcvtusi2sd %rdi, %xmm19, %xmm12
    vmovdqu64 %zmm12, (%rdx)
    vcvtusi2ss %edi, %xmm19, %xmm17
    vmovdqu64 %zmm17, 64(%rdx)
    vcvtusi2ssq -8(%rsp), %xmm19, %xmm19
    vmovdqu64 %zmm19, 128(%rdx)
    vcvtusi2sdl -8(%rsp), %xmm12, %xmm11
    vmovdqu64 %zmm11, 192(%rdx)
    .intel_syntax noprefix
    vcvtusi2sd xmm2, xmm12, rdi, {ru-sae}
    vcvtusi2ss xmm1, xmm12, rdi, {rd-sae}
    .att_syntax prefix
    vmovdqu64 %zmm2, 256(%rdx)
    vmovdqu64 %zmm1, 320(%rdx)
    vmovdqu (%rsi), %xmm0
    vcvtusi2sdq -8(%rsp), %xmm0, %xmm0
    vmovdqu64 %zmm0, 384(%rdx)
    mov %rdi, %rax
    vcvtusi2ss %rax, %xmm0, %xmm0
    vmovdqu64 %zmm0, 448(%rdx)
    jne .Lbad
    cmp %rdi, -8(%rsp)
    jne .Lbad
    cmp %rax, %rdi
    jne .Lbad
    xor %eax, %eax
    ret
.Lbad:
    mov $1, %eax
    ret

.globl to_int
.type to_int, @function
to_int:
    vmovdqu64 (%rdi), %zmm18
    mov (%rdi), %rax
    mov %rax, -16(%rsp)
    cmp %rdi, %rdi
    vcvttsd2usi %xmm18, %r11
    mov %r11, (%rsi)
    vcvttsd2usi -16(%rsp), %ecx
    mov %rcx, 8(%rsi)
    vcvttss2usi %xmm18, %r8d
    mov %r8, 16(%rsi)
    vcvttss2usi (%rdi), %rcx
    mov %rcx, 24(%rsi)
    vcvttsd2usi {sae}, %xmm18, %r9
    mov %r9, 32(%rsi)
    jne .Lbad
    cmp %rax, -16(%rsp)
    jne .Lbad
    xor %eax, %eax
    ret

.globl from_signed
.type from_signed, @function
from_signed:
    vmovdqu64 (%rsi), %zmm19
    vcvtsi2ss %rdi, %xmm19, %xmm17
    vmovdqu64 %zmm17, (%rdx)
    vcvtsi2sdl (%rsi), %xmm19, %xmm1
    vmovdqu64 %zmm1, 64(%rdx)
    .intel_syntax noprefix
    vcvtsi2sd xmm1, xmm1, rdi, {rz-sae}
    .att_syntax prefix
    vmovdqu64 %zmm1, 128(%rdx)
    ret

.globl to_signed
.type to_signed, @function
to_signed:
    vmovdqu64 (%rdi), %zmm25
    vcvtss2si {rd-sae}, %xmm25, %ecx
    mov %rcx, (%rsi)
    vcvtss2si {ru-sae}, %xmm25, %r11
    mov %r11, 8(%rsi)
    vcvtsd2si {rn-sae}, %xmm25, %ecx
    mov %rcx, 16(%rsi)
    vcvtsd2si {rz-sae}, %xmm25, %r11
    mov %r11, 24(%rsi)
    vcvttss2si {sae}, %xmm25, %rax
    mov %rax, 32(%rsi)
    vcvttsd2si {sae}, %xmm25, %eax
    mov %rax, 40(%rsi)
    ret

.globl to_unsigned
.type to_unsigned, @function
to_unsigned:
    vmovdqu64 (%rdi), %zmm25
    vstmxcsr -8(%rsp)
    vcvtsd2usi (%rdi), %eax
    mov %rax, (%rsi)
    vstmxcsr 8(%rsi)
    vldmxcsr -8(%rsp)
    vcvtsd2usi %xmm25, %rcx
    mov %rcx, 16(%rsi)
    vstmxcsr 12(%rsi)
    vldmxcsr -8(%rsp)
    vcvtss2usi %xmm25, %edx
    mov %rdx, 24(%rsi)
    vstmxcsr 32(%rsi)
    vldmxcsr -8(%rsp)
    vcvtss2usi (%rdi), %r11
    mov %r11, 40(%rsi)
    vstmxcsr 36(%rsi)
    vldmxcsr -8(%rsp)
    vcvtsd2usi {rd-sae}, %xmm25, %ecx
    mov %rcx, 48(%rsi)
    vcvtsd2usi {ru-sae}, %xmm25, %rax
    mov %rax, 56(%rsi)
    vcvtss2usi {rz-sae}, %xmm25, %edx
    mov %rdx, 64(%rsi)
    vcvtss2usi {rn-sae}, %xmm25, %r11
    mov %r11, 72(%rsi)
    ret
.section .note.GNU-stack,"",@progbits
