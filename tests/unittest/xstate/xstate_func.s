    .intel_syntax noprefix
    .text

/* Register image: zmm0-31 (64 bytes each), then k0-k7 (8 bytes each). */
.macro load_all p
    .irp r, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    vmovdqu64 zmm\r, [\p + \r * 64]
    .endr
    .irp r, 0,1,2,3,4,5,6,7
    kmovq k\r, [\p + 2048 + \r * 8]
    .endr
.endm

.macro store_all p
    .irp r, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    vmovdqu64 [\p + \r * 64], zmm\r
    .endr
    .irp r, 0,1,2,3,4,5,6,7
    kmovq [\p + 2048 + \r * 8], k\r
    .endr
.endm

/* void save_restore(int mode, void *area, const void *a, const void *b,
 *                   void *saved, void *restored)
 * Load a, save with XSAVE (mode 0), XSAVEC (1), XSAVEOPT (2) or XSAVE with
 * a 32-bit address (3), dump the
 * registers to saved, load b, XRSTOR, and dump the registers to restored. */
    .globl save_restore
save_restore:
    mov r10, rdx
    mov r11, rcx
    load_all r10
    mov eax, -1
    mov edx, -1
    cmp edi, 1
    je 1f
    cmp edi, 2
    je 2f
    cmp edi, 3
    je 4f
    xsave64 [rsi]
    jmp 3f
1:  xsavec64 [rsi]
    jmp 3f
2:  xsaveopt64 [rsi]
    jmp 3f
    /* Address-size prefix, for an area below 4 GiB. */
4:  xsave64 [esi]
3:  store_all r8
    load_all r11
    mov eax, -1
    mov edx, -1
    cmp edi, 3
    je 5f
    xrstor64 [rsi]
    jmp 6f
5:  xrstor64 [esi]
6:  store_all r9
    vzeroupper
    ret

/* void restore_masked(const void *area, const void *pattern, void *out, unsigned rfbm)
 * Load pattern, XRSTOR with EDX:EAX = -1:rfbm, dump the registers to out. */
    .globl restore_masked
restore_masked:
    mov r10, rsi
    mov r11, rdx
    load_all r10
    mov eax, ecx
    mov edx, -1
    xrstor64 [rdi]
    store_all r11
    vzeroupper
    ret

    .section .note.GNU-stack, "", @progbits
