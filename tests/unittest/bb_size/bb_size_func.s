.text
# void run16(uint8_t *dst, const uint8_t *src, uint64_t k, uint64_t tag)
# Loads zmm0-15 from src[64 * i], then stores each one byte-masked by k to
# dst[64 * i]. The 16 stores form one block whose rewrite is larger than a
# fragment can hold. RAX holds tag during the stores.
.globl run16
.type run16, @function
run16:
    call load_regs
    mov %rcx, %rax
    call store16
    ret

load_regs:
    kmovq %rdx, %k1
.irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    vmovdqu64 64*\i(%rsi), %zmm\i
.endr
    ret

# The call above ends the previous block, so this one starts at st0.
store16:
.irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
.globl st\i
st\i:
    vmovdqu8 %zmm\i, 64*\i(%rdi){%k1}
.endr
    ret
.section .note.GNU-stack,"",@progbits
