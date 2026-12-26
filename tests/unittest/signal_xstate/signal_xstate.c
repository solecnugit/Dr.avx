/* A signal handler sees the interrupted program's AVX-512 registers in the
 * xstate of uc_mcontext.fpregs (opmask, ZMM_Hi256 and Hi16_ZMM components),
 * and sigreturn loads what the handler left there. Checked for a raw kill,
 * the same on a sigaltstack, a UD2 fault, a timer signal taken in a loop, a
 * signal nested in a handler, a handler that edits the frame, and one that
 * returns through a copy of the frame it edited. Built
 * without vector code generation so that only the assembly touches them. */
#define _GNU_SOURCE
#include <cpuid.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>

extern void trigger(const void *pattern, int how, long pid, volatile char *flag, void *out);
extern void set_only(const void *pattern);
extern char trigger_ud2[];
extern void sigreturn_from(void *frame);

enum { KILL, UD2, TIMER };
static uint8_t pat_a[64], pat_b[64], pat_w[64];
static uint32_t off_k, off_hi256, off_hi16;
static volatile char flag;
static volatile int mode; /* 0 read, 1 nested, 2 write, 3 write a copy */
static _Alignas(16) uint8_t frame_copy[512];
static volatile int seen_ok, seen_bv, seen_z1, seen_z17;
static volatile uint64_t seen_k1;
static const uint8_t *volatile expect;
static int fails;

static void
check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "PASS" : "FAIL");
    fails += !ok;
}

/* Does the frame's xstate hold the state set from pattern p? */
static int
frame_matches(const ucontext_t *uc, const uint8_t *p)
{
    const uint8_t *x = (const uint8_t *)uc->uc_mcontext.fpregs;
    uint64_t bv = *(const uint64_t *)(x + 512);
    seen_bv = (int)(bv & 0xe0);
    static const uint8_t zero[64];
    const uint8_t *k = bv & 0x20 ? x + off_k : zero;
    const uint8_t *hi256 = bv & 0x40 ? x + off_hi256 : zero;
    const uint8_t *hi16 = bv & 0x80 ? x + off_hi16 : zero;
    seen_k1 = *(const uint64_t *)(k + 8);
    seen_z1 = hi256[32];
    seen_z17 = hi16[64];
    return memcmp(k + 8, p, 8) == 0 &&              /* k1 */
        memcmp(hi256 + 32, p + 32, 32) == 0 &&      /* zmm1 bits 511:256 */
        memcmp(hi256 + 64, zero, 32) == 0 &&        /* zmm2, cleared by VEX */
        memcmp(hi16 + 64, p, 64) == 0;              /* zmm17 */
}

static void
edit_frame(ucontext_t *uc, const uint8_t *p)
{
    uint8_t *x = (uint8_t *)uc->uc_mcontext.fpregs;
    *(uint64_t *)(x + 512) |= 0xe0;
    memcpy(x + off_k + 8, p, 8);
    memcpy(x + off_hi256 + 32, p + 32, 32);
    memcpy(x + off_hi16 + 64, p, 64);
}

static void
on_usr2(int sig, siginfo_t *si, void *ctx)
{
    seen_ok = frame_matches(ctx, pat_b);
}

static void
on_signal(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    if (sig == SIGILL)
        uc->uc_mcontext.gregs[REG_RIP] += 2;
    if (sig == SIGALRM)
        flag = 1;
    if (mode == 1) {
        set_only(pat_b);
        syscall(SYS_kill, getpid(), SIGUSR2);
        return;
    }
    seen_ok = frame_matches(uc, pat_a);
    if (mode >= 2)
        edit_frame(uc, pat_w);
    if (mode == 3) {
        /* The copy keeps the pointer to the edited xstate; pat_b is what
         * staying in the handler's registers would show. */
        memcpy(frame_copy, (char *)ctx - sizeof(void *), sizeof(frame_copy));
        set_only(pat_b);
        sigreturn_from(frame_copy);
    }
}

/* After the handler returned, the registers hold pattern p (zmm1 low half
 * from pat_a either way, since only the AVX-512 components were edited). */
static int
state_matches(const uint8_t *out, const uint8_t *p)
{
    static const uint8_t zero[32];
    return memcmp(out, pat_a, 32) == 0 && memcmp(out + 32, p + 32, 32) == 0 &&
        memcmp(out + 64, pat_a, 32) == 0 && memcmp(out + 96, zero, 32) == 0 &&
        memcmp(out + 128, p, 64) == 0 && memcmp(out + 192, p, 8) == 0;
}

static void
run(const char *name, int how, int m)
{
    char label[192];
    uint8_t out[200];
    mode = m;
    seen_ok = -1;
    seen_bv = -1;
    flag = 0;
    if (how == TIMER) {
        struct itimerval t = { { 0, 0 }, { 0, 20000 } };
        setitimer(ITIMER_REAL, &t, NULL);
    }
    trigger(pat_a, how, getpid(), &flag, out);
    snprintf(label, sizeof(label),
             "%s: handler sees ZMM/opmask in uc_mcontext (bv %02x k1 %016llx zmm1[32] %02x zmm17[0] %02x)",
             name, seen_bv & 0xff, (unsigned long long)seen_k1, seen_z1 & 0xff, seen_z17 & 0xff);
    check(label, seen_ok == 1);
    snprintf(label, sizeof(label), "%s: registers after sigreturn", name);
    check(label, state_matches(out, m >= 2 ? pat_w : pat_a));
}

int
main(void)
{
    uint32_t a, b, c, d;
    __cpuid_count(7, 0, a, b, c, d);
    if (!(b & (1u << 16)))
        return 0;
    __cpuid_count(0xd, 5, a, off_k, c, d);
    __cpuid_count(0xd, 6, a, off_hi256, c, d);
    __cpuid_count(0xd, 7, a, off_hi16, c, d);
    for (int i = 0; i < 64; ++i) {
        pat_a[i] = (uint8_t)(i * 37 + 11) | 1;
        pat_b[i] = (uint8_t)(i * 91 + 5) | 2;
        pat_w[i] = (uint8_t)(i * 53 + 3) | 4;
    }
    struct sigaction sa = { 0 };
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = on_signal;
    sigaction(SIGUSR1, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGALRM, &sa, NULL);
    sa.sa_sigaction = on_usr2;
    sigaction(SIGUSR2, &sa, NULL);

    run("kill", KILL, 0);
    run("ud2", UD2, 0);
    run("timer", TIMER, 0);
    run("edit frame", KILL, 2);
    run("sigreturn from a copied frame", KILL, 3);

    /* The nested handler sees the values the outer handler set. */
    mode = 1;
    seen_ok = -1;
    uint8_t out[200];
    trigger(pat_a, KILL, getpid(), &flag, out);
    check("nested: inner handler sees outer handler's ZMM/opmask", seen_ok == 1);
    check("nested: registers after sigreturn", state_matches(out, pat_a));

    stack_t ss = { .ss_sp = malloc(1 << 16), .ss_size = 1 << 16 };
    sigaltstack(&ss, NULL);
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sa.sa_sigaction = on_signal;
    sigaction(SIGUSR1, &sa, NULL);
    run("sigaltstack kill", KILL, 0);
    return fails != 0;
}
