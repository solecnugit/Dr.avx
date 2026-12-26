.text
.macro body name, value
.globl \name, \name\()_load, \name\()_end
\name:
    # Fill the trace cache with few basic blocks, without relying on padding.
    .rept 11
    movabs $0x123456789abcdef0, %rax
    .endr
    mov $\value, %eax
\name\()_load:
    add (%rdi), %eax
    ret
\name\()_end:
.endm
body first, 17
body second, 29
.section .note.GNU-stack,"",@progbits
