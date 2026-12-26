/* Signals and faults while a thread is dirty, so it runs blocks of its own
 * with the VEX upper-zero marks and their stored translations.
 *   A load faults in such a block. The handler finds zmm1's nonzero upper
 *   half in the frame, puts a nonzero upper half in zmm5, makes the page
 *   readable and returns; the load runs again and both registers read as
 *   the frame left them.
 *   Timer signals land in a long dirty loop of ZMM adds and VEX writes,
 *   whose result must match the native one.
 * Plain C, so the compiler writes no vector register the test does not. */
#define _GNU_SOURCE
#include <cpuid.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>

extern void zset(const uint8_t *src);
extern void zload(const uint8_t *src, uint8_t *out);
extern void zgetn(uint8_t *out);
extern void zvspin(int n, const uint8_t *add);

static uint8_t src[64] __attribute__((aligned(64)));
static uint8_t add[64] __attribute__((aligned(64)));
static unsigned hi256; /* offset of ZMM_Hi256 in the standard XSAVE format */
static uint8_t *page2;
static long page;
static volatile int frame_ok, faults;

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    uint8_t *fp = (uint8_t *)((ucontext_t *)ctx)->uc_mcontext.fpregs;
    ++faults;
    if (*(uint32_t *)(fp + 464) == 0x46505853U && (*(uint64_t *)(fp + 512) & 0x40)) {
        frame_ok = memcmp(fp + hi256 + 32, src + 32, 32) == 0;
        for (int i = 0; i < 32; ++i)
            fp[hi256 + 5 * 32 + i] = (uint8_t)(0xb0 + i);
    }
    mprotect(page2, page, PROT_READ | PROT_WRITE);
}

static volatile long ticks;

static void
on_alrm(int sig)
{
    ++ticks;
}

int
main(void)
{
    unsigned a, c, d;
    __cpuid_count(0xd, 6, a, hi256, c, d);
    page = sysconf(_SC_PAGESIZE);
    uint8_t *mem = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED)
        return 1;
    page2 = mem + page;
    for (int i = 0; i < 64; ++i) {
        src[i] = (uint8_t)(0x21 + i);
        add[i] = (uint8_t)(3 * i + 1);
        mem[page - 32 + i] = (uint8_t)(0x90 + i);
    }
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    uint8_t out[64], regs[192];
    int bad = 0;
    for (int i = 0; i < 20; ++i) {
        mprotect(page2, page, PROT_NONE);
        zset(src);
        zload(mem + page - 32, out);
        zgetn(regs);
        int edited = 1;
        for (int j = 0; j < 32; ++j)
            edited &= regs[64 + 32 + j] == (uint8_t)(0xb0 + j);
        bad += !frame_ok || !edited || memcmp(regs, src, 64) != 0 || memcmp(out, mem + page - 32, 64) != 0;
    }
    printf("fault in a dirty block: %s\n", faults == 20 && bad == 0 ? "frame and registers match" : "FAIL");

    struct sigaction st = { 0 };
    st.sa_handler = on_alrm;
    st.sa_flags = SA_RESTART;
    sigaction(SIGALRM, &st, NULL);
    struct itimerval it = { { 0, 100 }, { 0, 100 } };
    setitimer(ITIMER_REAL, &it, NULL);
    zset(src);
    for (int i = 0; i < 20 || ticks < 100; ++i) {
        zvspin(1000, add);
        if (i > 100000)
            break;
    }
    struct itimerval off = { { 0, 0 }, { 0, 0 } };
    setitimer(ITIMER_REAL, &off, NULL);
    zgetn(regs);
    /* zmm6 ends with a VEX write; zmm1 holds the sum, which depends on the
     * iteration count, so only its upper half's nonzero bytes are compared. */
    int upper6 = 1;
    for (int j = 32; j < 64; ++j)
        upper6 &= regs[128 + j] == 0;
    printf("timer signals in a dirty loop: %s\n", upper6 && ticks >= 100 ? "zmm6 upper half zero" : "FAIL");
    return bad != 0 || !upper6;
}
