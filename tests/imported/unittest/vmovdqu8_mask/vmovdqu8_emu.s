# File: vmovdqu8_emu.s

    .globl vmovdqu8_emu
    .type vmovdqu8_emu, @function
    .globl vmovdqu8_emu_xmm
    .type vmovdqu8_emu_xmm, @function

vmovdqu8_emu_xmm:
    # rdi = source_array (pointer to uint8_t[16])
    # rsi = dest_array   (pointer to uint8_t[16])
    # rdx = mask_value   (uint16_t mask for k1)

    # Empty-mask check: if mask==0, skip storing (no changes needed)
    push %rax
    push %rcx
    test    %dx, %dx
    jz      .L_xmm_skip_store

    # Full-mask check: if mask==0xFFFF, store all (no masking needed)
    cmpw    $0xffff, %dx
    je      .L_xmm_full_store

    # Partial-mask path: loop-based implementation
    # Allocate 32 bytes on stack (source + destination)
    subq    $32, %rsp

    # Load source data and store on stack
    vmovdqu (%rdi), %xmm1
    vmovdqu %xmm1, (%rsp)       # Store source data at offset 0

    # Load destination data and store on stack at offset 16
    vmovdqu (%rsi), %xmm2
    vmovdqu %xmm2, 16(%rsp)     # Store dest data at offset 16

    # Loop through 16 bytes, checking mask bit for each
    movl    $0, %ecx            # Loop counter (0-15)

.L_xmm_loop:
    # Check if bit %ecx is set in mask
    movl    %edx, %eax          # Copy mask to eax
    btl     %ecx, %eax          # Test bit %ecx in mask
    jnc     .L_xmm_skip_byte    # If bit not set, skip this byte

    # Copy byte from source to destination
    movb    (%rsp, %rcx), %al   # Load source byte from stack offset 0
    movb    %al, 16(%rsp, %rcx) # Store to dest area at offset 16

.L_xmm_skip_byte:
    incl    %ecx                # Increment counter
    cmpl    $16, %ecx           # Compare with 16
    jl      .L_xmm_loop         # Continue if < 16

    # Load result from stack and store to destination
    vmovdqu 16(%rsp), %xmm4     # Load from dest area at offset 16
    vmovdqu %xmm4, (%rsi)

    # Restore stack
    addq    $32, %rsp
    ret

.L_xmm_full_store:
    # Full-mask: unconditional store of all 16 elements
    vmovdqu (%rdi), %xmm1
    vmovdqu %xmm1, (%rsi)
    ret

.L_xmm_skip_store:
    # Empty-mask: no write
    ret

vmovdqu8_emu:
    # rdi = source_array (pointer to uint8_t[32])
    # rsi = dest_array   (pointer to uint8_t[32])
    # rdx = mask_value   (uint32_t mask for k1)

    # Empty-mask check: if mask==0, skip storing (no changes needed)
    test    %edx, %edx
    jz      .L_skip_store

    # Full-mask check: if mask==0xFFFFFFFF, store all (no masking needed)
    cmpl    $0xffffffff, %edx
    je      .L_full_store

    # Partial-mask path: loop-based implementation
    # Allocate 64 bytes on stack (source + destination)
    subq    $64, %rsp

    # Load source data and store on stack
    vmovdqu (%rdi), %ymm1
    vmovdqu %ymm1, (%rsp)       # Store source data at offset 0

    # Load destination data and store on stack at offset 32
    vmovdqu (%rsi), %ymm2
    vmovdqu %ymm2, 32(%rsp)     # Store dest data at offset 32

    # Loop through 32 bytes, checking mask bit for each
    movl    $0, %ecx            # Loop counter (0-31)

.L_loop:
    # Check if bit %ecx is set in mask
    movl    %edx, %eax          # Copy mask to eax
    btl     %ecx, %eax          # Test bit %ecx in mask
    jnc     .L_skip_byte        # If bit not set, skip this byte

    # Copy byte from source to destination
    movb    (%rsp, %rcx), %al   # Load source byte from stack offset 0
    movb    %al, 32(%rsp, %rcx) # Store to dest area at offset 32

.L_skip_byte:
    incl    %ecx                # Increment counter
    cmpl    $32, %ecx           # Compare with 32
    jl      .L_loop             # Continue if < 32

    # Load result from stack and store to destination
    vmovdqu 32(%rsp), %ymm4     # Load from dest area at offset 32
    vmovdqu %ymm4, (%rsi)

    # Restore stack
    addq    $64, %rsp
    ret

.L_full_store:
    # Full-mask: unconditional store of all 32 elements
    vmovdqu (%rdi), %ymm1
    vmovdqu %ymm1, (%rsi)
    ret

.L_skip_store:
    # Empty-mask: no write
    ret
