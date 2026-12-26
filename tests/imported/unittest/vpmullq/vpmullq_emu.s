        .text
        .att_syntax                # 使用 AT&T 语法
        .globl  vpmullq_emu
        .type   vpmullq_emu, @function

# --------------------------------------------------------------------
# void vpmullq_emu(uint64_t *in1, uint64_t *in2, uint64_t *out);
#   rdi = in1[4]   rsi = in2[4]   rdx = out[4]
# --------------------------------------------------------------------
vpmullq_emu:
        vmovdqu (%rsi), %ymm1                     # load  in2, it's the second src
        vmovdqu (%rdi), %ymm0                     # load  in1, it's the first src

        pushf
        pushq %rax
        pushq %rcx
        pushq %r9
        pushq %r10

        sub     $96, %rsp                         # 96‑byte scratch
        vmovdqu %ymm1,  32(%rsp)                   # spill [rsp+0]
        vmovdqu %ymm0,  (%rsp)                  # spill [rsp+32]

        movq    32(%rsp), %rax                    # a0 = in1[0]
        imulq   (%rsp),  %rax                     # a0 *= in2[0]

        movq    40(%rsp), %r9                     # a1 = in1[1]
        imulq   8(%rsp),  %r9                     # a1 *= in2[1]

        movq    48(%rsp), %rcx                    # a2 = in1[2]
        imulq   16(%rsp), %rcx                    # a2 *= in2[2]

        movq    56(%rsp), %r10                    # a3 = in1[3]
        imulq   24(%rsp), %r10                    # a3 *= in2[3]

        movq    %rax,  64(%rsp)
        movq    %r9,   72(%rsp)
        movq    %rcx,  80(%rsp)
        movq    %r10,  88(%rsp)

        vmovdqu 64(%rsp), %ymm2
        vmovdqu %ymm2,  (%rdx)

        add     $96, %rsp
        popq    %r10
        popq    %r9
        popq    %rcx
        popq    %rax
        popf
        ret

        .size   vpmullq_emu, .-vpmullq_emu
