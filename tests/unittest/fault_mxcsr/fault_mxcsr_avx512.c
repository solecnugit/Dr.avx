/* A signal taken inside VREDUCE, VRCP14 or VRSQRT14 must show the program's
 * MXCSR, and the program must keep it after the handler returns.  Each 512-bit
 * memory operand ends in an unmapped page; the SIGSEGV handler maps the page
 * and returns, so the instruction restarts under round-down.  Then VREDUCEPS
 * on a signaling NaN traps with every exception unmasked, and the SIGFPE
 * handler masks exceptions so the instruction completes on its return.
 * The expected values come from a native run; any mismatch exits 1.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

typedef uint32_t (*case_t)(const void *src, uint32_t mxcsr, void *out);
uint32_t reduceps_mem(const void *, uint32_t, void *);
uint32_t reducepd_mem(const void *, uint32_t, void *);
uint32_t rcp14ps_mem(const void *, uint32_t, void *);
uint32_t rsqrt14pd_mem(const void *, uint32_t, void *);
uint32_t reduceps_reg(const void *, uint32_t, void *);

static uint8_t *buf;
static volatile int sig_seen;
static volatile uint32_t sig_mxcsr;

static void
on_signal(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    (void)si;
    sig_seen = sig;
    sig_mxcsr = uc->uc_mcontext.fpregs->mxcsr;
    if (sig == SIGSEGV)
        mprotect(buf + 4096, 4096, PROT_READ | PROT_WRITE);
    else
        uc->uc_mcontext.fpregs->mxcsr |= 0x1f80;
}

static unsigned
sum(const uint8_t *p)
{
    unsigned s = 0;
    for (int i = 0; i < 64; ++i)
        s = s * 31 + p[i];
    return s;
}

int
main(void)
{
    static const struct {
        const char *name;
        case_t fn;
        int single;
        unsigned result; /* 0: approximation, not checked */
    } mem[] = { { "vreduceps", reduceps_mem, 1, 0x382d45b4 },
                { "vreducepd", reducepd_mem, 0, 0xf1e3b213 },
                { "vrcp14ps", rcp14ps_mem, 1, 0 },
                { "vrsqrt14pd", rsqrt14pd_mem, 0, 0 } };
    int fails = 0;
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_signal;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    buf = mmap(NULL, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    _Alignas(64) uint8_t out[64];
    for (unsigned c = 0; c < sizeof(mem) / sizeof(mem[0]); ++c) {
        uint8_t *src = buf + 4096 - 32; /* the upper 32 bytes are on the next page */
        for (int i = 0; i < 64; i += mem[c].single ? 4 : 8) {
            float f = 1.0f + (float)i / 3;
            double d = 1.0 + (double)i / 3;
            if (mem[c].single)
                memcpy(src + i, &f, 4);
            else
                memcpy(src + i, &d, 8);
        }
        mprotect(buf + 4096, 4096, PROT_NONE);
        sig_seen = 0;
        uint32_t after = mem[c].fn(src, 0x3f80, out);
        /* RCP14 and RSQRT14 results are approximations; print only the state. */
        printf("%-10s page fault: signal %d, handler MXCSR %04x, after %04x", mem[c].name, sig_seen,
               sig_mxcsr, after);
        if (mem[c].result != 0)
            printf(", result %08x", sum(out));
        printf("\n");
        if (sig_seen != SIGSEGV || sig_mxcsr != 0x3f80 || after != 0x3f80 ||
            (mem[c].result != 0 && sum(out) != mem[c].result)) {
            printf("FAIL %s\n", mem[c].name);
            ++fails;
        }
    }
    _Alignas(64) uint32_t snan[16];
    for (int i = 0; i < 16; ++i)
        snan[i] = i == 3 ? 0x7f812345 : 0x3fc00000;
    sig_seen = 0;
    uint32_t after = reduceps_reg(snan, 0x0000, out);
    printf("vreduceps  FP trap: signal %d, handler MXCSR %04x, after %04x, result %08x\n", sig_seen,
           sig_mxcsr, after, sum(out));
    if (sig_seen != SIGFPE || sig_mxcsr != 0x0001 || after != 0x1f81 || sum(out) != 0x9002720d) {
        printf("FAIL vreduceps FP trap\n");
        ++fails;
    }
    puts(fails ? "FAIL" : "PASS");
    return fails != 0;
}
