    .intel_syntax noprefix
    .text

/* State: ZMM1 = pattern, ZMM2 = pattern with bits 511:256 cleared by a VEX
 * load, ZMM17 = pattern, K1 = the pattern's first 8 bytes. */
.macro set_state p
    vmovdqu64 zmm1, [\p]
    vmovdqu64 zmm17, [\p]
    vmovdqu64 zmm2, [\p]
    vmovdqu ymm2, [\p]
    kmovq k1, [\p]
.endm

/* void get_state(void *out): ZMM1, ZMM2, ZMM17 (64 bytes each), then K1. */
    .globl get_state
get_state:
    vmovdqu64 [rdi], zmm1
    vmovdqu64 [rdi + 64], zmm2
    vmovdqu64 [rdi + 128], zmm17
    kmovq [rdi + 192], k1
    ret

/* void sigreturn_from(void *frame): rt_sigreturn as if frame's restorer ran. */
    .globl sigreturn_from
sigreturn_from:
    lea rsp, [rdi + 8]
    mov eax, 15            /* SYS_rt_sigreturn */
    syscall
    ud2

/* void set_only(const void *pattern) */
    .globl set_only
set_only:
    set_state rdi
    ret

/* void trigger(const void *pattern, int how, long pid, volatile char *flag, void *out)
 * Set the state, take one signal, then store the state to out.
 * how 0: kill(pid, SIGUSR1) by a raw syscall; 1: UD2 (SIGILL, the handler
 * skips it); 2: spin until a timer's SIGALRM handler sets *flag. */
    .globl trigger
    .globl trigger_ud2
trigger:
    mov r9, r8
    mov r10, rdx
    mov r11, rcx
    set_state rdi
    cmp esi, 1
    je 1f
    cmp esi, 2
    je 2f
    mov rdi, r10
    mov esi, 10            /* SIGUSR1 */
    mov eax, 62            /* SYS_kill */
    syscall
    jmp 3f
1:
trigger_ud2:
    ud2
    jmp 3f
2:  cmp byte ptr [r11], 0
    je 2b
3:  vmovdqu64 [r9], zmm1
    vmovdqu64 [r9 + 64], zmm2
    vmovdqu64 [r9 + 128], zmm17
    kmovq [r9 + 192], k1
    vzeroupper
    ret

    .section .note.GNU-stack, "", @progbits
