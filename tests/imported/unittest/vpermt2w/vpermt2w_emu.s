# File: vpermt2w_emu.s

    .globl vpermt2w_emu
    .type vpermt2w_emu, @function
vpermt2w_emu:
    # Input arguments:
    # rdi: data_array (pointer to unsigned short[16])
    # rsi: index_array (pointer to unsigned short[16])
    # rdx: mem_array (pointer to unsigned short[16])
    # rcx: mask_value (unsigned int)
    # r8:  result_array (pointer to unsigned short[16])

    push %rdx                       # Save rdx (mem_array pointer)
    push %rax                       # Save rax (used for index values)
    push %rcx                       # Save rcx (mask_value)
    pushf                           # Save EFLAGS to avoid pollution

    # Allocate stack space for local variables (96 bytes)
    sub     $128, %rsp
    
    # Load input arrays into registers then stack
    vmovdqu (%rdi), %ymm0           # Load data_array into ymm0, data_opnd
    vmovdqu (%rsi), %ymm3           # Load index_array into ymm3, idx_opnd
    vmovdqu (%rdx), %ymm4           # Load mem_array into ymm4, mem_opnd
    
    # Store them on stack for scalar access
    vmovdqu %ymm0, (%rsp)           # [rsp+0]   ← data_array[0..15]
    vmovdqu %ymm3, 32(%rsp)         # [rsp+32]  ← index_array[0..15]
    vmovdqu %ymm4, 64(%rsp)         # [rsp+64]  ← mem_array[0..15]

    xor     %ecx, %ecx              # i = 0

.Loop:
    # Load index = index_array[i]
    movzwl  32(%rsp,%rcx,2), %eax   # eax = *(uint16_t*)(rsp+32 + i*2)
    test    $0x10, %eax             # Test bit4 (0x10)
    jz      .Lfrom_data             # If bit4=0, select from data_array
    
    # — mem_array branch —
    and     $0x0f, %eax             # eax &= 0x0F, keep lower 4 bits
    movzwl  64(%rsp,%rax,2), %edx   # edx = mem_array[idx]
    jmp     .Lstore

.Lfrom_data:
    # — data_array branch —
    and     $0x0f, %eax             # eax &= 0x0F
    movzwl  (%rsp,%rax,2), %edx     # edx = data_array[idx]

.Lstore:
    # Store to result_array[i]
    movw    %dx, 96(%rsp,%rcx,2)       # *(uint16_t*)(r8 + i*2) = dx
    inc     %ecx                    # i++
    cmp     $16, %ecx
    jne     .Loop                   # If i < 16, continue

    # Restore stack and return
    vmovdqu 96(%rsp), %ymm0
    vmovdqu %ymm0, (%r8)
    add     $128, %rsp
    popf                            # Restore EFLAGS
    pop %rcx                        # Restore rcx
    pop %rax                        # Restore rax
    pop %rdx                        # Restore rdx
    ret
    