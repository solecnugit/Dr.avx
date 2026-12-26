# Each case runs a rip-relative instruction, then a rip-relative EVEX access
# that faults on guard (PROT_NONE). With the code cache out of rip-relative
# reach (-no_vm_reserve or -no_vm_base_near_app), DR loads both addresses into
# RAX after spilling it, and restores RAX after each instruction in a mangling
# epilogue that translates to the next one. The signal context must show the
# program's RAX.
        .bss
        .balign 4096
        .globl guard
guard:  .zero 8192
        .data
        .balign 64
buf:    .zero 256
km:     .word 0x5a5a
cnt:    .quad 0

        .text
.macro CASE name
        .globl \name
        .type \name, @function
\name:
        mov $0x5a5a, %eax
        kmovw %eax, %k1
        movabs $0x1111111111111111, %rax
.endm

# No rip-relative instruction before the faulting one.
CASE c_plain
        vpaddd %zmm1, %zmm1, %zmm3
        vmovdqu64 guard(%rip), %zmm2
        ret

CASE c_store_load
        vmovdqu32 %zmm1, buf(%rip){%k1}
        vmovdqu64 guard(%rip), %zmm2
        ret

CASE c_compress_mload
        vpcompressd %zmm1, buf(%rip){%k1}
        vmovdqu32 guard(%rip), %zmm2{%k1}
        ret

CASE c_store_compress
        vmovdqu32 %zmm1, buf(%rip){%k1}
        vpcompressd %zmm1, guard(%rip){%k1}
        ret

CASE c_bytestore_expand
        vmovdqu8 %zmm1, buf+64(%rip){%k1}
        vpexpandd guard(%rip), %zmm5{%k1}
        ret

CASE c_kmov_cmp
        kmovw km(%rip), %k2
        vcmpps $0, guard(%rip), %zmm1, %k3
        ret

# DR mangles this one but dravx does not rewrite it.
CASE c_dr_compress
        addq $0, cnt(%rip)
        vpcompressd %zmm1, guard(%rip){%k1}
        ret

        .section .note.GNU-stack,"",@progbits
