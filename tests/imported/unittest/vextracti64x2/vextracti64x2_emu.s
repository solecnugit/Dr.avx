.text
.globl vextracti64x2_emu
.type vextracti64x2_emu, @function
vextracti64x2_emu:
    # rdi = src (uint64_t[4])
    # rsi = dest base (uint64_t[2])

    mov     16(%rdi), %rax    # src[2]
    mov     %rax, 0(%rsi)
    mov     24(%rdi), %rax    # src[3]
    mov     %rax, 8(%rsi)
    ret

.size vextracti64x2_emu, .-vextracti64x2_emu 