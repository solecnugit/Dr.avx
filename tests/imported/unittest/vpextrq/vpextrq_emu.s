.text
.globl vpextrq_emu
.type vpextrq_emu, @function
vpextrq_emu:
    # rdi = src (uint64_t[2])
    # rsi = dest base (uint64_t[9])

    mov         8(%rdi), %rax         # Load src[1]
    mov         %rsi, %r8             # r8 = dest base pointer
    mov         %rax, 0x40(%r8)       # Store to dest[8]
    ret

.size vpextrq_emu, .-vpextrq_emu 