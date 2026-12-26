# File: vmovdqu16_emu.s

    .globl vmovdqu16_emu
    .type vmovdqu16_emu, @function
vmovdqu16_emu:
    # rdi = source_array (pointer to uint16_t[16])
    # rsi = dest_array   (pointer to uint16_t[16])
    # rdx = mask_value   (uint16_t mask for k1)

    # Empty-mask check: if mask==0, skip storing (no changes needed)
    test    %edx, %edx
    jz      .L_skip_store

    # Full-mask check: if mask==0xFFFF, store all (no masking needed)
    cmpl    $0xffff, %edx
    je      .L_full_store

    # Partial-mask path: we need to blend source and destination
    # 1. Load source data
    vmovdqu (%rdi), %ymm1

    # 2. Load destination data (for blending)
    vmovdqu (%rsi), %ymm2

    # 3. Create mask vector from the 16-bit mask value
    # First, create a table of mask bit values (1<<i)
    subq    $32, %rsp                # allocate 32 bytes on stack
    movabsq $0x0008000400020001, %rax # bits 0-3
    movq    %rax, (%rsp)
    movabsq $0x0080004000200010, %rax # bits 4-7
    movq    %rax, 8(%rsp)
    movabsq $0x0800040002000100, %rax # bits 8-11
    movq    %rax, 16(%rsp)
    movabsq $0x8000400020001000, %rax # bits 12-15
    movq    %rax, 24(%rsp)

    # 4. Load bit pattern table
    vmovdqu (%rsp), %ymm3
    addq    $32, %rsp                # restore stack

    # 5. Broadcast mask value to all 32-bit lanes
    movl    %edx, %eax
    vmovd   %eax, %xmm0
    vpbroadcastd %xmm0, %ymm0        # ymm0 = mask in each 32-bit lane

    # 6. AND with bit patterns to get per-element mask bits
    vpand   %ymm3, %ymm0, %ymm0      # ymm0 = mask_bits & bit_patterns

    # 7. Compare to create 0xFFFF/0x0000 mask per 16-bit element
    vpcmpeqw %ymm3, %ymm0, %ymm0     # ymm0 = mask vector (0xFFFF where bit set)

    # 8. Use the mask to blend source and destination
    # AVX2 doesn't have 16-bit granularity blend, so we use vpblendvb
    # which works at byte level
    vpblendvb %ymm0, %ymm1, %ymm2, %ymm4  # ymm4 = blend result

    # 9. Store the result
    vmovdqu %ymm4, (%rsi)
    ret

.L_full_store:
    # Full-mask: unconditional store of all 16 elements
    vmovdqu (%rdi), %ymm1
    vmovdqu %ymm1, (%rsi)
    ret

.L_skip_store:
    # Empty-mask: no write
    ret
