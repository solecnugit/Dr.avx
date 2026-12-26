# File: vpmovzxdq_emu.s
# Emulated version of vpmovzxdq that doesn't use AVX-512 instructions

    .globl vpmovzxdq_emu
    .type vpmovzxdq_emu, @function
vpmovzxdq_emu:
    # Input arguments:
    # rdi: source_array (pointer to uint32_t[4])
    # rsi: dest_array (pointer to uint64_t[4])
    # rdx: mask_value (uint8_t - 4-bit mask)

    # Save registers we'll modify
    push    %rbx
    push    %rcx
    push    %r8
    push    %r9

    # Initialize counters and masks
    xor     %rcx, %rcx        # Loop counter (0-3)
    mov     %rdx, %r8         # Copy the mask to r8

.loop:
    # Check if we've processed all 4 elements
    cmp     $4, %rcx
    jge     .done

    # Check if current bit in mask is set (test bit position in rcx)
    mov     $1, %r9
    shl     %cl, %r9          # Shift 1 left by rcx bits
    test    %r8, %r9
    jz      .skip_element     # If bit is not set, skip

    # Get current source element (32-bit)
    mov     (%rdi,%rcx,4), %ebx   # Load 32-bit value from source
    
    # Zero-extend to 64-bit (upper 32 bits are cleared by using ebx)
    mov     %rbx, (%rsi,%rcx,8)   # Store 64-bit value to destination

.skip_element:
    # Move to next element
    inc     %rcx
    jmp     .loop

.done:
    # Restore registers
    pop     %r9
    pop     %r8
    pop     %rcx
    pop     %rbx
    ret
    