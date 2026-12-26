.text
.globl upper
.type upper, @function
upper:
    vmovdqu64 (%rdi), %zmm1
    vxorps %xmm1, %xmm1, %xmm1
    vmovdqu64 %zmm1, (%rsi)
    vmovdqu64 (%rdi), %zmm1
    vmovdqu (%rdi), %ymm1
    vmovdqu64 %zmm1, 64(%rsi)
    vmovdqu64 (%rdi), %zmm1
    movdqu (%rdi), %xmm1
    vmovdqu64 %zmm1, 128(%rsi)
    vmovdqu %ymm1, 192(%rsi)
    vptest %ymm1, %ymm1
    vmovdqu64 %zmm1, 192(%rsi)
    vmovdqu64 (%rdi), %zmm9
    vmovdqu64 (%rdi), %zmm15
    call .Lvex_only
    vmovdqu64 %zmm9, 256(%rsi)
    vmovdqu64 %zmm15, 320(%rsi)
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rdi), %zmm15
    vmovdqu64 (%rdi), %zmm20
    vzeroupper
    vmovdqu64 %zmm0, 384(%rsi)
    vmovdqu64 %zmm15, 448(%rsi)
    vmovdqu64 %zmm20, 512(%rsi)
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rdi), %zmm15
    vzeroall
    vmovdqu64 %zmm0, 576(%rsi)
    vmovdqu64 %zmm15, 640(%rsi)
    vmovdqu64 %zmm20, 704(%rsi)
    vmovdqu64 (%rdi), %zmm3
    vmovntdqa aligned(%rip), %ymm3
    vmovdqu64 %zmm3, 768(%rsi)
    vmovdqu64 (%rdi), %zmm4
    vmovdqu64 ones(%rip), %zmm5
    vmovdqu indices(%rip), %ymm6
    vpgatherdd %ymm5, (%rdi,%ymm6,4), %ymm4
    vmovdqu64 %zmm4, 832(%rsi)
    vmovdqu64 %zmm5, 896(%rsi)
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm15
    vmovdqu (%rdi), %xmm0
    vmovdqu64 %zmm0, 960(%rsi)
    vpxor %xmm7, %xmm7, %xmm7
    vmovdqu (%rdi), %ymm7
    vmovdqu %ymm7, %ymm1
    vmovdqu %xmm7, %xmm2
    vmovdqu64 %zmm1, 1024(%rsi)
    vmovdqu64 %zmm2, 1088(%rsi)
    vmovdqu64 %zmm15, 1152(%rsi)
    vmovdqu64 (%rdi), %zmm1
    vmovdqu (%rdi), %ymm1
    vmovdqu64 %zmm1, 1216(%rsi)
    # Read three different marker words, first with a pending clear, then without.
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rdi), %zmm5
    vmovdqu64 (%rdi), %zmm15
    vmovdqu (%rdi), %ymm5
    xor %r8d, %r8d
    add $1280, %rsi
    call .Lgroup
    call .Lgroup
    # A narrow EVEX store must preserve the full source. A load and a scalar
    # move must clear their own upper halves, even across a block boundary.
    vmovdqu64 (%rdi), %zmm15
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rdi), %zmm1
    vpxor %ymm2, %ymm2, %ymm2
    vmovdqu64 %zmm2, (%rsi)
    vmovdqu32 %ymm15, (%rsi)
    vmovdqu32 (%rdi), %xmm0
    {evex} vmovsd (%rdi), %xmm1
    vmovdqu64 %zmm15, 64(%rsi)
    vmovdqu64 %zmm0, 128(%rsi)
    jmp .Lconsume
.Lconsume:
    vmovdqu64 %zmm1, 192(%rsi)
    # High registers have no marker. Read a high source, then write one.
    vmovdqu64 (%rdi), %zmm20
    vmovdqu32 %ymm20, %ymm15
    vmovdqu32 %xmm15, %xmm20
    vmovdqu64 %zmm15, 256(%rsi)
    vmovdqu64 %zmm20, 320(%rsi)
    add $384, %rsi
    vmovdqu64 lanes(%rip), %zmm3
    mov $255, %eax
    kmovw %eax, %k1
    call .Lindex
    vpgatherqq (%rdi,%zmm3,8), %zmm16{%k1}
    vmovdqu64 %zmm16, (%rsi)
    mov %r8d, %eax
    ret
.Lgroup:
    mov $0x7fffffff, %eax
    add $1, %eax
    stc
    vmovdqu64 %zmm0, (%rsi)
    vmovdqu64 %zmm5, 64(%rsi)
    vmovdqu64 %zmm15, 128(%rsi)
    lea 192(%rsi), %rsi
    jno .Lbad
    jnc .Lbad
    cmp $0x80000000, %eax
    jne .Lbad
    ret
.Lbad:
    mov $1, %r8d
    ret
.Lindex:
    vmovdqu lanes(%rip), %ymm3
    ret
.Lvex_only:
    vpxor %ymm9, %ymm9, %ymm9
    vmovdqu (%rdi), %ymm15
    ret

.globl trace_group
.type trace_group, @function
trace_group:
    vmovdqu64 (%rdi), %zmm0
    vmovdqu64 (%rdi), %zmm4
    vmovdqu64 (%rdi), %zmm8
    vmovdqu64 (%rdi), %zmm12
    test %edx, %edx
    jnz 1f
    vmovdqu (%rdi), %ymm0
1:  cmp $1, %edx
    jne 2f
    vmovdqu (%rdi), %ymm4
2:  cmp $2, %edx
    jne 3f
    vmovdqu (%rdi), %ymm8
3:  cmp $3, %edx
    jne 4f
    vmovdqu (%rdi), %ymm12
4:  mov $32, %ecx
    jmp .Lread
    # The first three marker checks in resolve_vex_upper all branch to
    # the same materialization path. Keep the group hot enough to trace.
.Lread:
    vmovdqu64 %zmm0, (%rsi)
    vmovdqu64 %zmm4, 64(%rsi)
    vmovdqu64 %zmm8, 128(%rsi)
    vmovdqu64 %zmm12, 192(%rsi)
    dec %ecx
    jnz .Lread
    ret

.globl long_block
.type long_block, @function
long_block:
    kmovq %rdx, %k1
    lea ones(%rip), %rcx
    vmovdqu64 (%rdi), %zmm2
    xor %eax, %eax
    .rept 48
    inc %eax
    .endr
    vmovdqu (%rdi), %ymm2
    # Expanding this entire run in one fragment exceeds the cache size limit.
    .rept 96
    vmovdqu8 (%rcx), %zmm21{%k1}{z}
    .endr
    vmovdqu64 %zmm2, (%rsi)
    vpmovb2m %zmm21, %k2
    kmovq %k2, %rcx
    cmp %rdx, %rcx
    jne 1f
    ret
1:  xor %eax, %eax
    ret
# EVEX register forms whose written register is not ModRM.reg. Each case
# writes zmm2 (or zmm18), which must read back zero above its width, while
# full reads of the untouched sources zmm1 and zmm3 (or zmm17) keep them.
.macro narrow_case insn:vararg
    vmovdqu64 (%rdi), %zmm1
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm3
    \insn
    vmovdqu64 %zmm2, (%rsi)
    vmovdqu64 %zmm1, 64(%rsi)
    vmovdqu64 %zmm3, 128(%rsi)
    add $192, %rsi
.endm
.macro high_case insn:vararg
    vmovdqu64 (%rdi), %zmm17
    vmovdqu64 (%rdi), %zmm18
    vmovdqu64 (%rdi), %zmm3
    \insn
    vmovdqu64 %zmm18, (%rsi)
    vmovdqu64 %zmm17, 64(%rsi)
    vmovdqu64 %zmm3, 128(%rsi)
    add $192, %rsi
.endm
.globl narrow_forms
.type narrow_forms, @function
narrow_forms:
    mov $0x0f, %eax
    kmovw %eax, %k1
    narrow_case {store} vmovdqu32 %ymm1, %ymm2
    narrow_case {store} vmovdqa64 %ymm1, %ymm2
    narrow_case {store} vmovdqu32 %ymm1, %ymm2{%k1}
    narrow_case {store} {evex} vmovups %xmm1, %xmm2
    narrow_case {store} {evex} vmovaps %ymm1, %ymm2
    narrow_case {store} {evex} vmovupd %ymm1, %ymm2
    narrow_case {store} {evex} vmovss %xmm1, %xmm3, %xmm2
    narrow_case {store} {evex} vmovsd %xmm1, %xmm3, %xmm2
    narrow_case {store} {evex} vmovq %xmm1, %xmm2
    narrow_case {evex} vmovntdqa aligned(%rip), %ymm2
    narrow_case {evex} vmovntdqa aligned(%rip), %xmm2
    narrow_case vpcompressd %ymm1, %ymm2
    narrow_case vcompresspd %xmm1, %xmm2{%k1}
    narrow_case vextracti32x4 $1, %ymm1, %xmm2
    narrow_case vextracti64x4 $1, %zmm1, %ymm2
    narrow_case vpmovqd %ymm1, %xmm2
    narrow_case {evex} vcvtps2ph $0, %ymm1, %xmm2
    high_case {store} vmovdqu32 %ymm17, %ymm18
    high_case {evex} vmovntdqa aligned(%rip), %ymm18
    high_case vpcompressq %ymm17, %ymm18
    high_case {store} {evex} vmovss %xmm17, %xmm3, %xmm18
    ret

.section .rodata
.balign 32
aligned:
    .quad 1, 2, 3, 4
indices:
    .long 0, 1, 2, 3, 4, 5, 6, 7
ones:
    .fill 64, 1, 255
lanes:
    .quad 0, 1, 2, 3, 4, 5, 6, 7
.section .note.GNU-stack,"",@progbits
