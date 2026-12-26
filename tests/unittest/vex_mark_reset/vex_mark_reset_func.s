# vex_write is built before any code that can make a ZMM0-15 upper half
# nonzero exists. Each first_* then makes ZMM1's upper half nonzero, and
# vex_write must still zero it.
.text
.macro FN name
.globl \name
.type \name, @function
\name:
.endm

# A VEX write zeroes bits 511:256.
FN vex_write
    vmovdqa %ymm0, %ymm1
    ret

# out[0..31] = ZMM1 bits 511:256.
FN read_upper
    vextracti64x4 $1, %zmm1, %ymm2
    vmovdqu %ymm2, (%rdi)
    ret

# first_*(buf, aux): buf holds 64 nonzero bytes.
FN first_load
    vmovdqu64 (%rdi), %zmm1
    ret

FN first_merge
    movl $0xf0, %eax
    kmovw %eax, %k1
    vmovdqu64 (%rdi), %zmm1{%k1}
    ret

# DR lists an expand's memory source as its destination.
FN first_expand
    movl $0xff00, %eax
    kmovw %eax, %k1
    vpexpandd (%rdi), %zmm1{%k1}
    ret

# DR lists VMOVNTDQA's register as its source.
FN first_ntload
    vmovntdqa (%rdi), %zmm1
    ret

FN first_bcast
    vpbroadcastq (%rdi), %zmm1
    ret

FN first_insert
    vinserti64x4 $1, (%rdi), %zmm1, %zmm1
    ret

# The load from aux faults once, before the ZMM load in the same block runs.
FN first_fault
    movq (%rsi), %rax
    vmovdqu64 (%rdi), %zmm1
    ret

# XSAVE and XRSTOR of the ZMM_Hi256 component only.
FN xsave_hi256
    movl $0x40, %eax
    xorl %edx, %edx
    xsave (%rdi)
    ret

FN first_xrstor
    movl $0x40, %eax
    xorl %edx, %edx
    xrstor (%rdi)
    ret

# The mask glibc's _dl_runtime_resolve_xsavec uses: SSE, AVX, MPX bound
# registers and the AVX-512 components.
FN xsavec_resolver
    movl $0xee, %eax
    xorl %edx, %edx
    xsavec (%rdi)
    ret

FN xrstor_resolver
    movl $0xee, %eax
    xorl %edx, %edx
    xrstor (%rdi)
    ret

# count_spin(&go, out): VEX writes, then 40 counted increments, until go is
# nonzero; out[0] = increments, out[1] = trips. A thread that resumes at the
# wrong pc inside the block breaks out[0] == 40 * out[1].
FN count_spin
    xor %r8d, %r8d
    xor %r9d, %r9d
1:
    vmovdqa %ymm0, %ymm1
    vmovdqa %ymm0, %ymm2
    vmovdqa %ymm0, %ymm3
    vmovdqa %ymm0, %ymm4
    .rept 40
    inc %r8
    .endr
    inc %r9
    cmpl $0, (%rdi)
    je 1b
    mov %r8, (%rsi)
    mov %r9, 8(%rsi)
    ret

# sys_spin(&go, &trips): VEX writes around a getpid syscall, so every trip
# passes through d_r_dispatch, until go is nonzero.
FN sys_spin
    push %rbx
    push %r12
    mov %rdi, %rbx
    mov %rsi, %r12
1:
    vmovdqa %ymm0, %ymm1
    mov $39, %eax
    syscall
    vmovdqa %ymm0, %ymm1
    incq (%r12)
    cmpl $0, (%rbx)
    je 1b
    pop %r12
    pop %rbx
    ret

# linked_spin(armed, delay, fire, buf, out): waits for *armed, counts delay
# down, then, if fire, branches straight to zmm_entry; both paths end in
# link_back, which writes ZMM1's upper half to out after a VEX write. A pass
# with fire = 0 builds every block here first, so the branch to zmm_entry
# later reaches it through a link, without leaving the cache.
FN linked_spin
1:
    vmovdqa %ymm0, %ymm1
    cmpl $0, (%rdi)
    je 1b
    dec %rsi
    jnz 1b
    test %rdx, %rdx
    jnz zmm_entry
link_back:
    vmovdqa %ymm0, %ymm1
    vextracti64x4 $1, %zmm1, %ymm2
    vmovdqu %ymm2, (%r8)
    ret

# zmm_entry(-, -, fire = 1, buf, out): the first ZMM write, then link_back.
FN zmm_entry
    vmovdqu64 (%rcx), %zmm1
    test %rdx, %rdx
    jnz link_back
    ud2

.section .note.GNU-stack,"",@progbits
