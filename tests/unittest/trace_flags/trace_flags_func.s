.text
.macro probe name, access:vararg
.globl \name
\name:
    mov $131072, %edi
    lea 3f(%rip), %r11
    xor %r9d, %r9d
    sub $8, %rsp
1:
    # Alternate fault sites so the indirect lookup runs even on hot traces.
    lea 2f(%rip), %r10
    lea 4f(%rip), %r8
    test $1024, %edi
    cmovnz %r8, %r10
    # Fault once every 1024 trips, including before the trace is hot.
    mov %rsp, %rdx
    test $1023, %edi
    cmovz %r9, %rdx
    movabs $0x100abc09fedcba98, %rax
    movabs $0x2007654321ca0123, %rcx
    mov $0x7fffffff, %esi
    add $1, %esi
    stc
    .ifc \name,call_loop
    # A fault in either callee resumes at its ret with the original call frame.
    lea 5f(%rip), %r11
    call *%r10
    jmp 3f
    .else
    jmp *%r10
    .endif
2:
    \access
    jmp 5f
4:
    \access
5:
    .ifc \name,call_loop
    ret
    .endif
3:
    dec %edi
    jnz 1b
    add $8, %rsp
    ret
.endm

probe load_loop, mov (%rdx), %r8
probe store_loop, mov %rsi, (%rdx)
probe compare_loop, cmp %rsi, (%rdx)
probe call_loop, mov (%rdx), %r8

# A backward call ends a trace at the callee's trace head. On successful
# calls the callee must see the original application return PC on the stack.
direct_target:
    cmp %r11, (%rsp)
    jne 1f
    ret
1:  ud2

.globl direct_loop, direct_site
direct_loop:
    sub $8, %rsp
    mov %rsp, %r9
    lea direct_site(%rip), %r10
    lea 2f(%rip), %r11
    xor %edx, %edx
    mov $8, %r8d
    mov $131072, %edi
1:
    # Every 1024th call faults writing its return address to address zero.
    test $1023, %edi
    cmovz %r8, %rsp
    movabs $0x100abc09fedcba98, %rax
    movabs $0x2007654321ca0123, %rcx
    mov $0x7fffffff, %esi
    add $1, %esi
    stc
direct_site:
    call direct_target
2:
    mov %r9, %rsp
    dec %edi
    jnz 1b
    add $8, %rsp
    ret
.section .note.GNU-stack,"",@progbits
