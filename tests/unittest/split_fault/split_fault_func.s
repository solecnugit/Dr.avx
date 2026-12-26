# Each case runs one instruction on (%rdi) with mask %rdx in k3, then
# stores zmm1, zmm17 and k4 to (%rsi).
.macro CASE name, insn:vararg
.text
.globl \name
.type \name, @function
\name:
    kmovq %rdx, %k3
    kxorq %k4, %k4, %k4
    vmovdqu64 init(%rip), %zmm1
    vmovdqu64 init+64(%rip), %zmm17
    vmovdqu64 init+128(%rip), %zmm29
    \insn
    vmovdqu64 %zmm1, (%rsi)
    vmovdqu64 %zmm17, 64(%rsi)
    kmovq %k4, 128(%rsi)
    ret
.endm

CASE ld64,    vmovdqu64 (%rdi), %zmm1
CASE ld64h,   vmovdqu64 (%rdi), %zmm17
CASE st64,    vmovdqu64 %zmm1, (%rdi)
CASE st64h,   vmovdqu64 %zmm17, (%rdi)
CASE ld32k,   vmovdqu32 (%rdi), %zmm1{%k3}
CASE st32k,   vmovdqu32 %zmm1, (%rdi){%k3}
CASE st32ky,  vmovdqu32 %ymm17, (%rdi){%k3}
CASE ld64k,   vmovdqu64 (%rdi), %zmm1{%k3}
CASE st64k,   vmovdqu64 %zmm17, (%rdi){%k3}
CASE ld8k,    vmovdqu8 (%rdi), %zmm1{%k3}
CASE ld8kx,   vmovdqu8 (%rdi), %xmm1{%k3}
CASE st8k,    vmovdqu8 %zmm1, (%rdi){%k3}
CASE st8ky,   vmovdqu8 %ymm1, (%rdi){%k3}
CASE st8kx,   vmovdqu8 %xmm17, (%rdi){%k3}
CASE ld16kz,  vmovdqu16 (%rdi), %zmm17{%k3}{z}
CASE st16k,   vmovdqu16 %zmm1, (%rdi){%k3}
CASE blend,   vpblendmd (%rdi), %zmm29, %zmm1{%k3}
CASE tern,    vpternlogd $0x96, (%rdi), %zmm29, %zmm1
CASE paddd,   vpaddd (%rdi), %zmm1, %zmm1
CASE paddk,   vpaddd (%rdi), %zmm29, %zmm1{%k3}
CASE addps,   vaddps (%rdi), %zmm29, %zmm17
CASE cmp,     vpcmpd $4, (%rdi), %zmm29, %k4
CASE perm,    vpermd (%rdi), %zmm29, %zmm1
CASE cvt,     vcvtdq2ps (%rdi), %zmm1
CASE zx,      vpmovzxbw (%rdi), %zmm1
CASE pmovdb,  vpmovdb %zmm29, (%rdi)
CASE cmprs,   vpcompressd %zmm29, (%rdi){%k3}
CASE cmprsy,  vpcompressd %ymm29, (%rdi){%k3}
CASE expand,  vpexpandd (%rdi), %zmm1{%k3}
CASE kst,     kmovq %k3, (%rdi)

.section .rodata
.balign 64
.globl init
init:
    .irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
        .long 0x3f800000 + \i * 0x01010101 + 0x00102030
        .long 0xc1000000 + \i * 0x00030507
    .endr
.section .note.GNU-stack,"",@progbits
