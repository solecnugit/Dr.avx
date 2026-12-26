#define _GNU_SOURCE
#include <immintrin.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

/* A 512-bit FP compare evaluates every lane before it raises anything:
 * a memory operand faults before any FP exception, masked exceptions set
 * the flags of all lanes, and with an unmasked exception MXCSR holds the
 * flags of all lanes. The output is compared with a native run. */

extern void cmp_ps_reg(void *a, void *b, uint32_t mxcsr, uint32_t *out);
extern void cmp_ps_mem(void *a, void *b, uint32_t mxcsr, uint32_t *out);
extern void cmp_pd_reg(void *a, void *b, uint32_t mxcsr, uint32_t *out);
extern void cmp_pd_mem(void *a, void *b, uint32_t mxcsr, uint32_t *out);

enum { NONE, SNAN, DENORM, QNAN };
static long page;
static uint8_t *bad;
static char seen[64];
static int unmasked;

static void
on_signal(int s, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    size_t n = strlen(seen);
    snprintf(seen + n, sizeof(seen) - n, " %s/%d/%04x", s == SIGFPE ? "FPE" : "SEGV", si->si_code,
             uc->uc_mcontext.fpregs->mxcsr);
    /* Retry with every exception masked. */
    uc->uc_mcontext.fpregs->mxcsr = 0x1f80;
    if (s == SIGSEGV)
        mprotect(bad, page, PROT_READ | PROT_WRITE);
}

static void
put(uint8_t *v, int dbl, int lane, int kind)
{
    if (dbl) {
        uint64_t x = kind == SNAN ? 0x7ff0000000000001ULL : kind == DENORM ? 1 : kind == QNAN ? 0x7ff8000000000000ULL : 0x3ff0000000000000ULL;
        memcpy(v + 8 * lane, &x, 8);
    } else {
        uint32_t x = kind == SNAN ? 0x7f800001U : kind == DENORM ? 0x80000001U : kind == QNAN ? 0x7fc00000U : 0x3f800000U;
        memcpy(v + 4 * lane, &x, 4);
    }
}

/* Without arguments only the cases dravx gets right: masked exceptions, and
 * the memory fault that comes before any FP exception. "all" adds unmasked
 * exceptions in both halves of a 512-bit compare. */
int
main(int argc, char **argv)
{
    unmasked = argc > 1;
    page = sysconf(_SC_PAGESIZE);
    uint8_t *map = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED)
        return 1;
    bad = map + page;
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_signal;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    static const uint32_t csrs[] = { 0x1f80, 0x1f00, 0x1e80, 0x1e00, 0x1fc0, 0x1f40 };
    static const int kinds[][2] = { { SNAN, DENORM }, { DENORM, SNAN }, { NONE, SNAN }, { SNAN, NONE },
                                    { DENORM, NONE }, { NONE, DENORM }, { QNAN, DENORM } };
    for (int dbl = 0; dbl < 2; ++dbl) {
        for (int form = 0; form < 3; ++form) { /* register, memory, memory with a bad upper half */
            for (unsigned c = 0; c < sizeof(csrs) / sizeof(csrs[0]); ++c) {
                for (unsigned d = 0; d < sizeof(kinds) / sizeof(kinds[0]); ++d) {
                    uint8_t *a = map, *b = form == 2 ? bad - 32 : map + 128;
                    memset(map, 0, page);
                    int lanes = dbl ? 8 : 16;
                    for (int i = 0; i < lanes; ++i) {
                        put(a, dbl, i, NONE);
                        put(b, dbl, i, NONE);
                    }
                    put(a, dbl, 0, kinds[d][0]);
                    put(a, dbl, lanes / 2 + 2, kinds[d][1]);
                    if (!unmasked && form != 2 && (csrs[c] & 0x1f80) != 0x1f80)
                        continue;
                    if (form == 2)
                        mprotect(bad, page, PROT_NONE);
                    seen[0] = 0;
                    uint32_t out[2];
                    void (*fn)(void *, void *, uint32_t, uint32_t *) =
                        dbl ? (form ? cmp_pd_mem : cmp_pd_reg) : (form ? cmp_ps_mem : cmp_ps_reg);
                    fn(a, b, csrs[c], out);
                    mprotect(bad, page, PROT_READ | PROT_WRITE);
                    printf("%s %s mxcsr=%04x lanes=%d,%d: signals%s, then k=%04x mxcsr=%04x\n",
                           dbl ? "pd" : "ps", form == 0 ? "reg" : form == 1 ? "mem" : "page", csrs[c],
                           kinds[d][0], kinds[d][1], seen[0] ? seen : " none", out[0], out[1]);
                }
            }
        }
    }
    puts("PASS");
    return 0;
}
