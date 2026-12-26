.text
.att_syntax

.globl vpandq_emu
.type vpandq_emu, @function

# --------------------------------------------------------------------
# void vpandq_emu(uint64_t *in1, uint64_t *in2, uint64_t *out)
#   rdi = in1[4]
#   rsi = in2[4]
#   rdx = out[4]
# --------------------------------------------------------------------
vpandq_emu:
    # Initialize loop counter
    xorq    %rcx, %rcx         # i = 0
    
.loop_start:
    # Check if i < 4
    cmpq    $4, %rcx
    jge     .loop_end
    
    # Calculate offset: i * 8
    movq    %rcx, %r8
    shlq    $3, %r8            # r8 = i * 8 (since each uint64_t is 8 bytes)
    
    # Load in1[i], AND with in2[i], store to out[i]
    movq    (%rdi,%r8), %rax   # load in1[i]
    andq    (%rsi,%r8), %rax   # rax &= in2[i]
    movq    %rax, (%rdx,%r8)   # store out[i]
    
    # Increment counter and loop
    incq    %rcx
    jmp     .loop_start
    
.loop_end:
    ret

.size vpandq_emu, .-vpandq_emu 