.text
/* void run(uint8_t *dst, const uint8_t *src, uint64_t k, int pattern)
 * Loads zmm0-3 from src and k1 from k, sets the flags by pattern (0: ZF PF
 * CF, 1: OF SF AF) and RAX to a tag, then calls a block of four byte-masked
 * stores of zmm0-3 to dst. Reading four ZMMs makes the first store's
 * rewrite resolve their upper halves together, saving the flags in RAX. */
.globl run
.type run, @function
run:
    call load_regs
    test %ecx, %ecx
    jnz 1f
    xor %r8d, %r8d
    stc
    jmp 2f
1:  mov $0x7f, %r8b
    add $1, %r8b
2:  movabs $0x1122334455667788, %rax
    call store4
    ret

load_regs:
    kmovq %rdx, %k1
.irp i, 0,1,2,3
    vmovdqu64 64*\i(%rsi), %zmm\i
.endr
    ret

/* The call ends the previous block, so this one starts at st0. */
store4:
.irp i, 0,1,2,3
.globl st\i
st\i:
    vmovdqu8 %zmm\i, 64*\i(%rdi){%k1}
.endr
    ret
.section .note.GNU-stack,"",@progbits
