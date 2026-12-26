.text
.macro save
    vmovdqu64 %zmm25, (%rsi)
    add $64, %rsi
    vmovdqu64 64(%rdi), %zmm25
.endm
.macro immediate op, bc=0
    \op $255, %zmm22, %zmm25{%k1}
    save
    \op $7, (%rcx), %zmm25{%k1}{z}
    save
    \op $0, %ymm25, %ymm25{%k1}{z}
    save
    \op $17, %xmm22, %xmm25
    save
    .if \bc
        \op $33, (%rcx){1to\bc}, %zmm25{%k1}
        save
    .endif
    jmp 1f
1:
.endm
.macro variable op, bc=0
    \op %zmm25, %zmm22, %zmm25{%k1}
    save
    \op (%rcx), %zmm2, %zmm25{%k1}{z}
    save
    \op %ymm25, %ymm22, %ymm25
    save
    \op %xmm25, %xmm2, %xmm25{%k1}
    save
    .if \bc
        \op (%rcx){1to\bc}, %zmm22, %zmm25{%k1}
        save
    .endif
    jmp 1f
1:
.endm
.globl shifts
.type shifts, @function
shifts:
    vmovdqu64 (%rdi), %zmm2
    vmovdqu64 (%rdi), %zmm22
    vmovdqu64 64(%rdi), %zmm25
    kmovd %edx, %k1
    mov %rdi, -96(%rsp)
    .irp op, vpsllq,vpsrlq,vpsraq,vpslld,vpsrld,vpsrad,vpsllw,vpsrlw,vpsraw
        \op %xmm25, %zmm2, %zmm25{%k1}
        save
        \op 64(%rdi), %ymm22, %ymm25{%k1}{z}
        save
        \op %xmm25, %xmm2, %xmm25
        save
        jmp 1f
1:
    .endr
    .irp op, vpsllq,vpsrlq,vpsraq,vprolq,vprorq
        immediate \op,8
    .endr
    .irp op, vpslld,vpsrld,vpsrad,vprold,vprord
        immediate \op,16
    .endr
    .irp op, vpsllw,vpsrlw,vpsraw
        immediate \op
    .endr
    .irp op, vpsllvq,vpsrlvq,vpsravq,vprolvq,vprorvq
        variable \op,8
    .endr
    .irp op, vpsllvd,vpsrlvd,vpsravd,vprolvd,vprorvd
        variable \op,16
    .endr
    .irp op, vpsllvw,vpsrlvw,vpsravw
        variable \op
    .endr
    .irp op, vpslldq,vpsrldq
        \op $7, %zmm22, %zmm25
        save
        \op $1, (%rdi), %ymm25
        save
        \op $16, %xmm25, %xmm25
        save
    .endr
    .irp op, vprolq,vprorq,vprold,vprord
        vmovdqu64 (%rdi), %zmm15
        \op $64, %xmm15, %xmm15
        vmovdqu64 %zmm15, (%rsi)
        \op $19, %ymm22, %ymm15
        vmovdqu64 %zmm15, 64(%rsi)
        \op $255, (%rdi), %xmm15
        vmovdqu64 %zmm15, 128(%rsi)
        \op $33, %zmm15, %zmm15
        vmovdqu64 %zmm15, 192(%rsi)
        add $256, %rsi
    .endr
    xor %eax, %eax
    cmp %rdi, -96(%rsp)
    cmove %rsi, %rax
    ret
.section .note.GNU-stack,"",@progbits
