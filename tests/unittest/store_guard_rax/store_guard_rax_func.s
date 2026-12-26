/* f(src, mask, dst): a masked store whose address uses RAX and whose full
 * operand crosses into the next page, which only inactive elements reach.
 * Hardware suppresses those. *_index addresses dst as -0x40(%rcx,%rax,2)
 * with RAX = 4. One function per rewriter path that guards element-wise
 * stores: compress, masked byte/word moves, and byte/word narrowing. */
.text
.macro def name
.globl \name
.type \name, @function
\name:
.endm
.macro base load, kmov, op, src, mem
    \load (%rdi), %zmm0
    \kmov %rsi, %k1
    mov %rdx, %rax
    \op \src, \mem{%k1}
    ret
.endm
.macro body name, load, kmov, op, src
def \name\()_base
    base \load, \kmov, \op, \src, (%rax)
def \name\()_index
    \load (%rdi), %zmm0
    \kmov %rsi, %k1
    mov $4, %eax
    lea 0x38(%rdx), %rcx
    \op \src, -0x40(%rcx,%rax,2){%k1}
    ret
.endm
    body compressw, vmovdqu16, kmovq, vpcompressw, %zmm0
    body compressd, vmovdqu32, kmovq, vpcompressd, %zmm0
    body storeb, vmovdqu8, kmovq, vmovdqu8, %zmm0
    body storew, vmovdqu16, kmovq, vmovdqu16, %zmm0
    body movwb, vmovdqu16, kmovq, vpmovwb, %zmm0
    body movdw, vmovdqu32, kmovq, vpmovdw, %zmm0
.section .note.GNU-stack,"",@progbits
