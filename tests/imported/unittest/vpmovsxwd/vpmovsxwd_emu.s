# File: vpmovsxwd_emu.s
# Emulated version of vpmovsxwd without k-mask semantics

    .globl vpmovsxwd_emu
    .type vpmovsxwd_emu, @function
vpmovsxwd_emu:
    # rdi: source_array (uint16_t[4])
    # rsi: dest_array (uint32_t[4])
    # rdx: mask_value (ignored)

    movswl  (%rdi), %eax
    mov     %eax, (%rsi)

    movswl  2(%rdi), %eax
    mov     %eax, 4(%rsi)

    movswl  4(%rdi), %eax
    mov     %eax, 8(%rsi)

    movswl  6(%rdi), %eax
    mov     %eax, 12(%rsi)

    ret
    

