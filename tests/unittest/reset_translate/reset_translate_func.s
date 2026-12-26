# uint64_t spin(uint64_t n): each iteration runs eight VEX writes, then adds
# 40 to RCX one at a time, so the result is 40 * n exactly when no app
# instruction is skipped or repeated.
.text
.globl spin
.type spin, @function
spin:
    mov %rdi, %rdx
    xor %ecx, %ecx
1:
.irp r, 0,2,3,4,5,6,7,8
    vmovdqa %ymm1, %ymm\r
.endr
.rept 40
    add $1, %rcx
.endr
    dec %rdx
    jnz 1b
    mov %rcx, %rax
    ret

# The first block that can make a ZMM0-15 upper half nonzero.
.globl zmm_load
.type zmm_load, @function
zmm_load:
    vmovdqu64 (%rdi), %zmm1
    ret
.section .note.GNU-stack,"",@progbits
