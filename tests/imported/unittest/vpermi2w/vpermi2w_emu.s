# File: vpermi2w_emu.s - Emulation of vpermi2w instruction

    .globl vpermi2w_emu
    .type vpermi2w_emu, @function
vpermi2w_emu:
    # Input arguments:
    # rdi: data_array (pointer to unsigned short[16])
    # rsi: index_array (pointer to unsigned short[16])
    # rdx: mem_array (pointer to unsigned short[16])
    # rcx: mask_value (unsigned int)
    # r8:  result_array (pointer to unsigned short[16])

    pushq   %rbp
    movq    %rsp, %rbp
    pushq   %r12
    pushq   %r13
    pushq   %r14
    pushq   %r15
    pushq   %rbx

    # r12 = data_array, r13 = index_array, r14 = mem_array, r15 = result_array
    movq    %rdi, %r12
    movq    %rsi, %r13
    movq    %rdx, %r14
    movq    %r8, %r15
    
    xorq    %rbx, %rbx          # rbx = i = 0
.loop:
    cmpq    $16, %rbx
    jge     .done
    
    # Get the current index value at index_array[i]
    movzwq  (%r13,%rbx,2), %rax
    
    # Check if bit 4 (0x10) is set (index_array[i] & 0x10)
    testq   $0x10, %rax
    jz      .select_from_data    # If bit 4 is 0, select from data_array
    
.select_from_mem:
    # Select from mem_array using index & 0xF
    andq    $0xF, %rax
    movzwq  (%r14,%rax,2), %rdx
    movw    %dx, (%r15,%rbx,2)
    jmp     .next
    
.select_from_data:
    # Select from data_array using index & 0xF
    andq    $0xF, %rax
    movzwq  (%r12,%rax,2), %rdx
    movw    %dx, (%r15,%rbx,2)
    
.next:
    incq    %rbx
    jmp     .loop
    
.done:
    popq    %rbx
    popq    %r15
    popq    %r14
    popq    %r13
    popq    %r12
    leave
    ret
