/* Where a dirty episode starts. A thread runs blocks without the VEX
 * upper-zero marks only while every ZMM0-15 upper half is zero. XRSTOR and
 * sigreturn load upper halves: one that loads a nonzero upper half into zmm1
 * makes the thread dirty, so a later VEX write to ymm1 still zeroes it.
 * Plain C, so the compiler writes no vector register the test does not. */
#define _GNU_SOURCE
#include <cpuid.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>

extern void zset(const uint8_t *src);
extern void zget(uint8_t *out);
extern void vexw(void);
extern void vzu(void);
extern void xsave_all(uint8_t *area);
extern void xrstor_all(const uint8_t *area);

static uint8_t src[64] __attribute__((aligned(64)));
static uint8_t area[8192] __attribute__((aligned(64)));
static unsigned hi256; /* offset of ZMM_Hi256 in the standard XSAVE format */

static int
upper_zero(const uint8_t *z, int from)
{
    for (int j = from; j < 64; ++j) {
        if (z[j] != 0)
            return 0;
    }
    return 1;
}

static void
report(const char *name, int bad)
{
    printf("%s: %s\n", name, bad == 0 ? "upper half zero" : "FAIL: upper half kept");
}

/* The handler puts src[32..63] above ymm1 in the frame. */
static int frame_edited;

static void
on_usr1(int sig, siginfo_t *si, void *ctx)
{
    uint8_t *fp = (uint8_t *)((ucontext_t *)ctx)->uc_mcontext.fpregs;
    if (*(uint32_t *)(fp + 464) != 0x46505853U)
        return;
    *(uint64_t *)(fp + 512) |= 0x40;
    memcpy(fp + hi256 + 32, src + 32, 32);
    frame_edited = 1;
}

int
main(void)
{
    unsigned a, c, d;
    __cpuid_count(0xd, 6, a, hi256, c, d);
    uint8_t out[64];
    for (int i = 0; i < 64; ++i)
        src[i] = (uint8_t)(0x71 + i);
    int bad = 0, total = 0;
    /* An XSAVE image with src in zmm1, loaded while every upper half is zero. */
    zset(src);
    xsave_all(area);
    vzu();
    bad = 0;
    for (int i = 0; i < 200; ++i) {
        xrstor_all(area);
        vexw();
        zget(out);
        bad += !upper_zero(out, 32);
    }
    report("ymm1 write after XRSTOR", bad);
    total += bad;
    xrstor_all(area);
    zget(out);
    printf("zmm1 after XRSTOR:%s\n", memcmp(out, src, 64) == 0 ? " as saved" : " FAIL: differs");
    vzu();

    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_usr1;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGUSR1, &sa, NULL);
    bad = 0;
    for (int i = 0; i < 200; ++i) {
        vzu();
        raise(SIGUSR1);
        zget(out);
        int loaded = memcmp(out + 32, src + 32, 32) == 0;
        vexw();
        zget(out);
        bad += !loaded || !upper_zero(out, 32);
    }
    report(frame_edited ? "ymm1 write after sigreturn" : "ymm1 write after sigreturn (no frame)", bad);
    return total + bad != 0;
}
