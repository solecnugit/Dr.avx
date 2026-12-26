.text
/* void trloop(const void *ymm, void *area, void *out, int n)
 * Each trip: VEX write ymm1, XRSTOR the area (ZMM_Hi256 only, upper of
 * zmm1 nonzero), VEX write ymm1 again, then store zmm1 to out. */
.globl trloop
trloop:
    mov %rdx, %r8
    mov %ecx, %r9d
1:  vmovdqu (%rdi), %ymm1
    mov $0x40, %eax
    xor %edx, %edx
    xrstor (%rsi)
    vmovdqu (%rdi), %ymm1
    vmovdqu64 %zmm1, (%r8)
    dec %r9d
    jnz 1b
    vzeroupper
    ret
.section .note.GNU-stack,"",@progbits
