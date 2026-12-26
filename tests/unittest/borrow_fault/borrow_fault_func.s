/* Each case loads zmm0-31 from init (%rdi), runs one register-form AVX-512
 * instruction (lead) and then one that faults on mem (%rsi), and stores
 * zmm0-31 to out (%rdx). The _lead variant stops after the lead: its output
 * is the state the fault's signal context must show.
 */
.macro LOADZ
.irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    vmovdqu64 64*\i(%rdi), %zmm\i
.endr
    movabs $0x5a5a5a5a5a5a5a5a, %rax
    kmovq %rax, %k1
.endm

.macro STOREZ
.irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    vmovdqu64 %zmm\i, 64*\i(%rdx)
.endr
    ret
.endm

.macro CASE name, lead, follow
    .globl \name\()_lead, \name\()_pair
\name\()_lead:
    LOADZ
    \lead
    STOREZ
\name\()_pair:
    LOADZ
    \lead
    \follow
    nop /* ends the ZMM upper resolution's look-ahead at the follower */
    STOREZ
.endm

.text
CASE cmpd_add, "vpcompressd %ymm2, %ymm1{%k1}", "vaddps (%rsi), %zmm3, %zmm4"
CASE cmpd_load, "vpcompressd %ymm2, %ymm1{%k1}", "vmovdqu64 (%rsi), %zmm1"
CASE cmpb_tern, "vpcompressb %zmm2, %zmm1{%k1}", "vpternlogd $0x96, (%rsi), %zmm15, %zmm14"
CASE cmpps_add, "vcompressps %ymm2, %ymm15{%k1}", "vaddps (%rsi), %zmm3, %zmm4"
CASE cmpd15_add, "vpcompressd %zmm2, %zmm15{%k1}", "vaddps (%rsi), %zmm3, %zmm4"
CASE cmpq_tern, "vpcompressq %zmm15, %zmm14{%k1}", "vpternlogd $0x96, (%rsi), %zmm15, %zmm14"
CASE cmpq_sd, "vpcompressq %zmm15, %zmm14{%k1}", "vaddsd (%rsi), %xmm21, %xmm22"
CASE exppd_add, "vexpandpd %xmm15, %xmm14{%k1}", "vaddps (%rsi), %zmm3, %zmm4"
CASE expd_vex, "vpexpandd %zmm14, %zmm15{%k1}", "vmovups (%rsi), %ymm6"
CASE expd_mem, "vpexpandd 64(%rdi), %zmm15{%k1}", "vaddsd (%rsi), %xmm21, %xmm22"
CASE tern_add, "vpternlogd $0x5a, %zmm15, %zmm14, %zmm13{%k1}{z}", "vpaddd (%rsi), %zmm14, %zmm15{%k1}"
CASE perm_tern, "vpermt2q %zmm15, %zmm14, %zmm13", "vpternlogd $0x96, (%rsi), %zmm15, %zmm14"

.section .note.GNU-stack,"",@progbits
