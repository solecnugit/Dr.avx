# vbmi2(data, out, mask, mem, store, valid): every operand form of VBMI
# vpmultishiftqb and the VBMI2 instructions. Each result is saved as a full
# ZMM, so the zeroing of the bits above an XMM or YMM destination is checked
# too. mem and store point at a guard page when the mask is zero, which every
# form except vpmultishiftqb must not touch. valid is always readable.
# Returns the end of the output.
.text
.macro save reg=%zmm26
    vmovdqu64 \reg, (%rsi)
    add $64, %rsi
.endm
.macro init
    vmovdqu64 (%rdi), %zmm26
    vmovdqu64 (%rdi), %zmm3
.endm
.globl vbmi2
.type vbmi2, @function
vbmi2:
    kmovq %rdx, %k1
    vmovdqu64 64(%rdi), %zmm1
    vmovdqu64 128(%rdi), %zmm21
    vmovdqu64 192(%rdi), %zmm2
    .irp op,vpshldw,vpshldd,vpshldq,vpshrdw,vpshrdd,vpshrdq
        init
        \op $9, %zmm21, %zmm1, %zmm26{%k1}
        save
        \op $17, (%rcx), %zmm26, %zmm26{%k1}{z}
        save
        \op $0, %ymm26, %ymm21, %ymm26
        save
        \op $35, %xmm1, %xmm21, %xmm26{%k1}{z}
        save
        \op $255, %zmm2, %zmm3, %zmm3{%k1}
        save %zmm3
        \op $1, 32(%rcx), %ymm3, %ymm3{%k1}
        save %zmm3
        jmp 1f
1:
    .endr
    .irp op,vpshldd,vpshrdd
        init
        \op $13, 4(%rcx){1to16}, %zmm1, %zmm26{%k1}
        save
        \op $31, 8(%rcx){1to8}, %ymm21, %ymm3{%k1}{z}
        save %zmm3
    .endr
    .irp op,vpshldq,vpshrdq
        init
        \op $45, 8(%rcx){1to8}, %zmm1, %zmm26{%k1}
        save
        \op $63, 16(%rcx){1to2}, %xmm21, %xmm3{%k1}{z}
        save %zmm3
    .endr
    .irp op,vpshldvw,vpshldvd,vpshldvq,vpshrdvw,vpshrdvd,vpshrdvq
        init
        \op %zmm21, %zmm1, %zmm26{%k1}
        save
        \op (%rcx), %zmm21, %zmm26{%k1}{z}
        save
        \op %ymm26, %ymm21, %ymm26
        save
        \op %xmm1, %xmm21, %xmm26{%k1}{z}
        save
        \op %zmm2, %zmm1, %zmm3{%k1}
        save %zmm3
        \op %zmm3, %zmm3, %zmm3
        save %zmm3
        \op 32(%rcx), %ymm2, %ymm3{%k1}
        save %zmm3
        jmp 1f
1:
    .endr
    init
    vpshldvd 4(%rcx){1to16}, %zmm1, %zmm26{%k1}
    save
    vpshrdvd 4(%rcx){1to8}, %ymm1, %ymm3{%k1}{z}
    save %zmm3
    vpshldvq 8(%rcx){1to8}, %zmm21, %zmm3{%k1}
    save %zmm3
    vpshrdvq 8(%rcx){1to4}, %ymm21, %ymm26{%k1}
    save
    # vpmultishiftqb reads all of its memory operand whatever the mask.
    init
    vpmultishiftqb %zmm21, %zmm1, %zmm26{%k1}
    save
    vpmultishiftqb (%r9), %zmm1, %zmm26{%k1}{z}
    save
    vpmultishiftqb 8(%r9){1to8}, %zmm2, %zmm26{%k1}
    save
    vpmultishiftqb %ymm21, %ymm2, %ymm3
    save %zmm3
    vpmultishiftqb 16(%r9), %xmm1, %xmm3{%k1}{z}
    save %zmm3
    vpmultishiftqb %zmm2, %zmm3, %zmm3{%k1}
    save %zmm3
    vpmultishiftqb 24(%r9){1to4}, %ymm26, %ymm26
    save
    jmp 1f
1:
    .irp op,vpcompressb,vpcompressw
        init
        \op %zmm21, %zmm26{%k1}
        save
        \op %zmm1, %zmm26{%k1}{z}
        save
        \op %ymm2, %ymm3{%k1}
        save %zmm3
        \op %xmm21, %xmm3{%k1}{z}
        save %zmm3
        \op %zmm3, %zmm3{%k1}
        save %zmm3
        \op %zmm1, (%r8){%k1}
        \op %ymm21, 64(%r8){%k1}
        \op %xmm2, 128(%r8){%k1}
        \op %zmm26, %zmm3
        save %zmm3
        jmp 1f
1:
        add $256, %r8
    .endr
    .irp op,vpexpandb,vpexpandw
        init
        \op (%rcx), %zmm26{%k1}
        save
        \op 3(%rcx), %zmm26{%k1}{z}
        save
        \op %zmm21, %zmm26{%k1}
        save
        \op %ymm1, %ymm3{%k1}{z}
        save %zmm3
        save %zmm1
        \op %xmm2, %xmm3
        save %zmm2
        \op 5(%rcx), %xmm3{%k1}
        save %zmm3
        \op %zmm3, %zmm3{%k1}
        save %zmm3
        \op %zmm2, %zmm26
        save
        jmp 1f
1:
    .endr
    mov %rsi, %rax
    ret

# edge(mem): the active lanes of each masked load end exactly at mem+32,
# which is the start of an unreadable page.
.globl edge
.type edge, @function
edge:
    vmovdqu64 64(%rdi), %zmm1
    vmovdqu64 128(%rdi), %zmm21
    mov $0xffffffff, %eax
    kmovq %rax, %k2
    mov $0xffff, %eax
    kmovq %rax, %k3
    mov $0xff, %eax
    kmovq %rax, %k4
    mov $0xf, %eax
    kmovq %rax, %k5
    init
    vpshldw $3, (%rcx), %zmm1, %zmm26{%k3}
    save
    vpshrdd $7, (%rcx), %zmm1, %zmm26{%k4}{z}
    save
    vpshldvq (%rcx), %zmm21, %zmm26{%k5}
    save
    vpshrdvw (%rcx), %zmm21, %zmm3{%k3}{z}
    save %zmm3
    vpexpandb (%rcx), %zmm26{%k2}
    save
    vpexpandw (%rcx), %zmm3{%k3}{z}
    save %zmm3
    vpcompressb %zmm1, (%rcx){%k2}
    vpcompressw %zmm21, (%rcx){%k3}
    mov %rsi, %rax
    ret
.section .note.GNU-stack,"",@progbits
