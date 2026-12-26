#define _GNU_SOURCE
#include <cpuid.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

/* A register-form compress, expand, ternlog or permute borrows vector
 * registers and may keep them borrowed into the next instruction. When that
 * next instruction faults, the signal context and the registers after the
 * handler returns must hold the program's values in all of zmm0-31.
 */

#define CASES(X)                                                                         \
    X(cmpd_add) X(cmpd_load) X(cmpb_tern) X(cmpps_add) X(cmpd15_add) X(cmpq_tern)      \
    X(cmpq_sd) X(exppd_add) X(expd_vex) X(expd_mem) X(tern_add) X(perm_tern)
#define DECL(n)                                                    \
    extern void n##_lead(const uint8_t *, uint8_t *, uint8_t *); \
    extern void n##_pair(const uint8_t *, uint8_t *, uint8_t *);
CASES(DECL)
static const struct {
    const char *name;
    void (*lead)(const uint8_t *, uint8_t *, uint8_t *);
    void (*pair)(const uint8_t *, uint8_t *, uint8_t *);
} cases[] = {
#define ROW(n) { #n, n##_lead, n##_pair },
    CASES(ROW)
};

static uint8_t init[32 * 64], want_ctx[32 * 64], want_after[32 * 64], after[32 * 64];
static unsigned off_ymm, off_zmm_hi, off_hi16;
static long page;
static uint8_t *bad;
static int faults;
static char report[512];

/* zmm i from the XSAVE image; a component absent from XSTATE_BV is zero. */
static void
context_zmm(const uint8_t *fp, int i, uint8_t *z)
{
    uint64_t bv = *(const uint64_t *)(fp + 512);
    memset(z, 0, 64);
    if (i < 16) {
        memcpy(z, fp + 160 + 16 * i, 16);
        if (bv & 4)
            memcpy(z + 16, fp + off_ymm + 16 * i, 16);
        if (bv & 64)
            memcpy(z + 32, fp + off_zmm_hi + 32 * i, 32);
    } else if (bv & 128)
        memcpy(z, fp + off_hi16 + 64 * (i - 16), 64);
}

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    const uint8_t *fp = (const uint8_t *)uc->uc_mcontext.fpregs;
    char *r = report;
    ++faults;
    if (*(const uint32_t *)(fp + 464) != 0x46505853U)
        r += sprintf(r, " no-xsave");
    else {
        for (int i = 0; i < 32; ++i) {
            uint8_t z[64];
            context_zmm(fp, i, z);
            if (memcmp(z, want_ctx + 64 * i, 64) != 0)
                r += sprintf(r, " zmm%d", i);
        }
    }
    if (mprotect(bad, page, PROT_READ | PROT_WRITE) != 0)
        _exit(2);
}

int
main(void)
{
    unsigned a, b, c, d;
    __cpuid_count(0xd, 2, a, b, c, d);
    off_ymm = b;
    __cpuid_count(0xd, 6, a, b, c, d);
    off_zmm_hi = b;
    __cpuid_count(0xd, 7, a, b, c, d);
    off_hi16 = b;
    for (int i = 0; i < (int)sizeof(init); ++i)
        init[i] = (uint8_t)(i * 37 + 11);
    page = sysconf(_SC_PAGESIZE);
    bad = mmap(NULL, page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (bad == MAP_FAILED)
        return 1;
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    int failed = 0;
    for (int n = 0; n < (int)(sizeof(cases) / sizeof(cases[0])); ++n) {
        for (int i = 0; i < page; ++i)
            bad[i] = (uint8_t)(i * 13 + 5);
        cases[n].lead(init, bad, want_ctx);
        cases[n].pair(init, bad, want_after);
        mprotect(bad, page, PROT_NONE);
        faults = 0;
        report[0] = 0;
        cases[n].pair(init, bad, after);
        mprotect(bad, page, PROT_READ | PROT_WRITE);
        char late[512], *l = late;
        late[0] = 0;
        for (int i = 0; i < 32; ++i) {
            if (memcmp(after + 64 * i, want_after + 64 * i, 64) != 0)
                l += sprintf(l, " zmm%d", i);
        }
        if (faults != 1) {
            printf("FAIL: %s: %d faults\n", cases[n].name, faults);
            ++failed;
        } else if (report[0] || late[0]) {
            printf("FAIL: %s: context%s; after return%s\n", cases[n].name, report[0] ? report : " ok",
                   late[0] ? late : " ok");
            ++failed;
        }
    }
    if (failed)
        return 1;
    printf("PASS (%d cases)\n", (int)(sizeof(cases) / sizeof(cases[0])));
    return 0;
}
