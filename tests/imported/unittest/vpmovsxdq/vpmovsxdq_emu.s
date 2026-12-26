# File: vpmovsxdq_emu.s
# Emulated version of vpmovsxdq that doesn't use AVX-512 instructions

    .globl vpmovsxdq_emu
    .type vpmovsxdq_emu, @function
vpmovsxdq_emu:
    # Input arguments:
    # rdi: source_array (pointer to uint32_t[2])
    # rsi: dest_array (pointer to uint64_t[2])
    # rdx: mask_value (ignored, since {k0} implies no masking)

    # Sign-extend two 32-bit integers to 64-bit using scalar regs
    movslq  (%rdi), %rax         # sign-extend source[0] -> rax
    movslq  4(%rdi), %rbx        # sign-extend source[1] -> rbx

    # Load current destination so upper qwords [2,3] are preserved
    vmovdqu64 (%rsi), %ymm10

    # Overwrite lanes 0 and 1 with the sign-extended values
    vmovq   %rax, %xmm10
    vpinsrq $1, %rbx, %xmm10, %xmm10

    # Store full 32 bytes back
    vmovdqu64 %ymm10, (%rsi)

    ret
    

