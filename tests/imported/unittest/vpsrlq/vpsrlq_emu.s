.text
.globl vpsrlq_emu
.type vpsrlq_emu, @function
vpsrlq_emu:
    # rdi = src (uint64_t[4])
    # rsi = dest (uint64_t[4])

    mov     (%rdi), %rax
    shr     $7, %rax
    mov     %rax, (%rsi)

    mov     8(%rdi), %rax
    shr     $7, %rax
    mov     %rax, 8(%rsi)

    mov     16(%rdi), %rax
    shr     $7, %rax
    mov     %rax, 16(%rsi)

    mov     24(%rdi), %rax
    shr     $7, %rax
    mov     %rax, 24(%rsi)

    ret

.size vpsrlq_emu, .-vpsrlq_emu 