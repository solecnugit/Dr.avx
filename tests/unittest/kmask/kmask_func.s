.text
.globl kmask_func
.type kmask_func, @function
kmask_func:
    kmovq %rdi, %k1
    kmovq %rsi, %k2
    mov $-1, %rax
    mov %rax, -8(%rsp)
    cmp %rax, %rax
    kmovw %eax, %k3
    mov $-1, %rcx
    kmovw %k3, %ecx
    mov %rcx, 0(%rdx)
    mov %rax, 8(%rdx)
    kmovq %k1, %k3
    kmovb %k3, %k3
    kmovq %k3, %rax
    mov %rax, 16(%rdx)
    kunpckbw %k2, %k1, %k3
    kmovq %k3, %rax
    mov %rax, 24(%rdx)
    setz 32(%rdx)
    mov -8(%rsp), %rax
    mov %rax, 40(%rdx)
    kortestd %k1, %k2
    setz 48(%rdx)
    setc 56(%rdx)
    ktestw %k2, %k1
    setz 64(%rdx)
    setc 72(%rdx)
    kshiftrb $8, %k1, %k3
    kmovq %k3, 80(%rdx)
    kshiftlq $64, %k2, %k3
    kmovq %k3, 88(%rdx)
    kxnorw %k1, %k2, %k3
    kmovq %k3, 96(%rdx)
    knotb %k1, %k3
    kmovq %k3, 104(%rdx)
    kandnd %k2, %k1, %k3
    kmovq %k3, 112(%rdx)
    kaddw %k2, %k1, %k3
    kmovq %k3, 120(%rdx)
    kunpckdq %k2, %k1, %k3
    kmovq %k3, 128(%rdx)
    kmovd 128(%rdx), %k3
    kmovq %k3, 136(%rdx)
    ret
.section .note.GNU-stack,"",@progbits
