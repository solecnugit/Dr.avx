    .globl vpermt2d_emu
    .type vpermt2d_emu, @function
vpermt2d_emu:
    # rdi: uint32_t data_array[8]
    # rsi: uint32_t index_array[8]
    # rdx: uint32_t mem_array[8]
    # rcx: mask_value (unused here)
    # r8:  uint32_t result_array[8]

    push    %rdx
    push    %rax
    pushf

    sub     $128, %rsp               # 4×32B = 128B

    vmovdqu (%rdi), %ymm0            # data_array
    vmovdqu (%rsi), %ymm3            # index_array
    vmovdqu (%rdx), %ymm4            # mem_array

    vmovdqu %ymm0,    (%rsp)         # [rsp+0]   data
    vmovdqu %ymm3, 32(%rsp)          # [rsp+32]  index
    vmovdqu %ymm4, 64(%rsp)          # [rsp+64]  mem

    xor    %ecx, %ecx                # i = 0
.Loop:
    # load idx = index_array[i]
    movl   32(%rsp,%rcx,4), %eax     # eax = *(uint32_t*)(rsp+32 + i*4)
    test   $0x8, %eax                # bit3?
    jz     .FromData
    # from mem_array
    and    $0x7, %eax                # idx &= 7
    movl   64(%rsp,%rax,4), %edx     # edx = mem_array[idx]
    jmp    .Store

.FromData:
    and    $0x7, %eax
    movl   (%rsp,%rax,4), %edx       # edx = data_array[idx]

.Store:
    movl   %edx, 96(%rsp,%rcx,4)     # result[i] = edx
    inc    %ecx
    cmp    $8, %ecx
    jne    .Loop

    vmovdqu 96(%rsp), %ymm0
    vmovdqu %ymm0, (%r8)

    add     $128, %rsp
    popf
    pop     %rax
    pop     %rdx
    ret
