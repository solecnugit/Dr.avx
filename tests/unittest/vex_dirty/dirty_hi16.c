/* A nonzero ZMM16-31 upper half does not make a thread dirty: no VEX
 * instruction writes ZMM16-31, and a lowered EVEX write to XMM16-31 always
 * stores the zeros above it. So the thread keeps running blocks without the
 * VEX upper-zero marks while zmm17 holds 64 nonzero bytes, and zmm17 must
 * still read as natively:
 *   beside VEX writes to ymm1, and after an EVEX write to xmm17 that zeroes
 *   bits 511:128;
 *   in a signal frame, and after a handler edits it there;
 *   in an XSAVE image, and after an XRSTOR loads it back;
 *   in the frame of a fault, and after the faulting load runs again.
 * Plain C without library calls between setting and reading zmm17, so
 * nothing but the test writes a vector register in between. */
#define _GNU_SOURCE
#include <cpuid.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

extern void zset17(const uint8_t *src);
extern void zget17(uint8_t *out);
extern void vexw(void);
extern void lowhi(void);
extern void xsave_all(uint8_t *area);
extern void xrstor_all(const uint8_t *area);

static uint8_t src[64] __attribute__((aligned(64)));
static uint8_t src2[64] __attribute__((aligned(64)));
static uint8_t area[8192] __attribute__((aligned(64)));
static unsigned hi16; /* offset of Hi16_ZMM in the standard XSAVE format */
static volatile uint8_t *page;
static volatile int frame_seen, frame_ok;

static int
same(const volatile uint8_t *a, const uint8_t *b, int from, int n)
{
    for (int j = from; j < n; ++j) {
        if (a[j] != b[j])
            return 0;
    }
    return 1;
}

static int
zero_from(const uint8_t *z, int from)
{
    for (int j = from; j < 64; ++j) {
        if (z[j] != 0)
            return 0;
    }
    return 1;
}

/* zmm17 in a signal frame, or NULL when the frame carries no Hi16_ZMM. */
static uint8_t *
frame_zmm17(void *ctx)
{
    uint8_t *fp = (uint8_t *)((ucontext_t *)ctx)->uc_mcontext.fpregs;
    if (*(uint32_t *)(fp + 464) != 0x46505853U || !(*(uint64_t *)(fp + 512) & 0x80))
        return NULL;
    return fp + hi16 + 64;
}

static void
on_usr1(int sig, siginfo_t *si, void *ctx)
{
    uint8_t *z = frame_zmm17(ctx);
    frame_seen = z != NULL;
    if (z == NULL)
        return;
    frame_ok = same(z, src, 0, 64);
    for (int j = 0; j < 64; ++j)
        z[j] = src2[j];
}

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    uint8_t *z = frame_zmm17(ctx);
    frame_seen = z != NULL;
    frame_ok = z != NULL && same(z, src, 0, 64);
    mprotect((void *)page, getpagesize(), PROT_READ | PROT_WRITE);
}

static int failed;

static void
say(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "as native" : "FAIL");
    failed += !ok;
}

int
main(void)
{
    unsigned a, c, d;
    __cpuid_count(0xd, 7, a, hi16, c, d);
    for (int i = 0; i < 64; ++i) {
        src[i] = (uint8_t)(0x71 + i);
        src2[i] = (uint8_t)(0x13 + 3 * i);
    }
    uint8_t out[64];
    int ok = 1;
    for (int i = 0; i < 200; ++i) {
        zset17(src);
        vexw();
        zget17(out);
        ok &= same(out, src, 0, 64);
    }
    say("zmm17 beside VEX writes", ok);
    ok = 1;
    for (int i = 0; i < 200; ++i) {
        zset17(src);
        lowhi();
        zget17(out);
        ok &= zero_from(out, 16);
    }
    say("xmm17 write zeroes bits 511:128", ok);

    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_usr1;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGUSR1, &sa, NULL);
    zset17(src);
    raise(SIGUSR1);
    zget17(out);
    say("zmm17 in a signal frame", frame_seen && frame_ok);
    say("zmm17 after the handler edits the frame", frame_seen && same(out, src2, 0, 64));

    zset17(src);
    xsave_all(area);
    zset17(src2);
    xrstor_all(area);
    zget17(out);
    say("zmm17 in an XSAVE image", same(area + hi16 + 64, src, 0, 64));
    say("zmm17 after XRSTOR", same(out, src, 0, 64));

    page = mmap(NULL, getpagesize(), PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    sa.sa_sigaction = on_segv;
    sigaction(SIGSEGV, &sa, NULL);
    frame_seen = frame_ok = 0;
    zset17(src);
    (void)page[0];
    zget17(out);
    say("zmm17 in the frame of a fault", frame_seen && frame_ok);
    say("zmm17 after the faulting load", same(out, src, 0, 64));
    return failed != 0;
}
