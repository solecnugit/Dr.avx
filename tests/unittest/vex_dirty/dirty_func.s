# Helpers for the dirty-mode tests. A VEX write zeroes bits 511:256 of its
# register, which dravx leaves to a mark that blocks get only while a ZMM
# upper half may be nonzero.
.text
.macro FN name
.globl \name
.type \name, @function
\name:
.endm

# zset(src): zmm1 = src[0..63], a nonzero upper half.
FN zset
    vmovdqu64 (%rdi), %zmm1
    ret

# zget(out): out[0..63] = zmm1.
FN zget
    vmovdqu64 %zmm1, (%rdi)
    ret

# vexw(): a VEX write to ymm1, which zeroes the upper half of zmm1.
FN vexw
    vaddps %ymm2, %ymm2, %ymm1
    ret

# via_jmp(fn): a tail jump to fn.
FN via_jmp
    jmp *%rdi

# slow_vexw(dst, src, n): copies n bytes, makes a syscall in the same
# block, then jumps to %r10 from that block. A signal that lands in the copy
# interrupts a block with a syscall and an indirect exit.
FN slow_vexw
    mov %rdx, %rcx
    rep movsb
    mov $39, %eax
    syscall
    jmp *%r10

# vexloop(): %r9d VEX writes to ymm1, each of which zeroes the upper half of
# zmm1. The loop head starts a trace.
FN vexloop
    vaddps %ymm2, %ymm2, %ymm1
    dec %r9d
    jnz vexloop
    ret

# zset2(src): zset, in a block built only after the dirty build aborted.
FN zset2
    vmovdqu64 (%rdi), %zmm1
    ret

# zset17(src): zmm17 = src[0..63].
FN zset17
    vmovdqu64 (%rdi), %zmm17
    ret

# zget17(out): out[0..63] = zmm17.
FN zget17
    vmovdqu64 %zmm17, (%rdi)
    ret

# vzu(): VZEROUPPER, which leaves ZMM16-31 alone.
FN vzu
    vzeroupper
    ret

# lowhi(): an EVEX write to xmm17, which zeroes bits 511:128 of zmm17.
FN lowhi
    vaddps %xmm2, %xmm2, %xmm17
    ret

# xsave_all(area), xrstor_all(area): every state component the OS enabled.
FN xsave_all
    mov $-1, %eax
    mov $-1, %edx
    xsave (%rdi)
    ret

FN xrstor_all
    mov $-1, %eax
    mov $-1, %edx
    xrstor (%rdi)
    ret

# zspin(n, add): zmm4 = add[0..63], then n times zmm1 += zmm4 as qwords, one
# block per iteration.
FN zspin
    vmovdqu64 (%rsi), %zmm4
1:
    vpaddq %zmm4, %zmm1, %zmm1
    dec %edi
    jnz 1b
    ret

# zvspin(n, add): zmm4 = add[0..63], then n times zmm1 += zmm4 and a VEX
# write to ymm6, which zeroes the upper half of zmm6.
FN zvspin
    vmovdqu64 (%rsi), %zmm4
1:
    vpaddq %zmm4, %zmm1, %zmm1
    vaddps %ymm2, %ymm2, %ymm6
    dec %edi
    jnz 1b
    ret

# zload(src, out): zmm3 = src[0..63], then out[0..63] = zmm3.
FN zload
    vmovdqu64 (%rdi), %zmm3
    vmovdqu64 %zmm3, (%rsi)
    ret

# zgetn(out): out = zmm1, zmm5, zmm6 as 64 bytes each.
FN zgetn
    vmovdqu64 %zmm1, (%rdi)
    vmovdqu64 %zmm5, 64(%rdi)
    vmovdqu64 %zmm6, 128(%rdi)
    ret

.section .note.GNU-stack,"",@progbits
