#define _GNU_SOURCE
#include <immintrin.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

/* A faulting instruction must leave the program's own register values in
 * the signal context, never a temporary of the code that replaced it. */

#define CASES(X)                                                                    \
    X(c_ld64, 32, 0) X(c_st64, 32, 0) X(c_ld32k, 32, 0) X(c_st32k, 32, 0)          \
    X(c_ld8k, 4, 0) X(c_st8k, 4, 0) X(c_ld16kz, 4, 0) X(c_st16k, 4, 0)              \
    X(c_blend, 32, 0) X(c_tern, 32, 0) X(c_paddd, 32, 0) X(c_cvt, 32, 0)            \
    X(c_cmp, 32, 0) X(c_cmpss, 0, 0) X(c_pmovdb, 8, 0) X(c_cmprs, 4, 0)            \
    X(c_expand, 4, 0) X(c_kst, 4, 0) X(c_far, 32, 1) X(c_farst, 4, 1)              \
    X(c_p_mov, 32, 0) X(c_p_tern, 32, 0) X(c_p_cmp, 32, 0) X(c_p_st, 32, 0)        \
    X(c_p_blend, 32, 0) X(c_b_mul, 0, 0) X(c_b_fma, 0, 0) X(c_rip_add, 0, 2)    \
    X(c_rip_ld8k, 0, 2) X(c_rip_cmprs, 0, 2)
#define DECL(n, before, far) extern void n(uint8_t *, uint64_t);
CASES(DECL)
static const struct {
    const char *name;
    void (*fn)(uint8_t *, uint64_t);
    int before, far; /* bytes of the operand before the bad page; far disp, 2: rip_area */
} cases[] = {
#define ROW(n, before, far) { #n, n, before, far },
    CASES(ROW)
};
extern const uint8_t ymm_init[16 * 32];
extern uint8_t rip_area[8192]; /* its second page is the bad page of rip cases */

static const struct {
    const char *name;
    int reg;
    uint64_t value;
} gprs[] = {
    { "rax", REG_RAX, 0xa0a1a2a3a4a5a6a7ULL }, { "rbx", REG_RBX, 0xb0b1b2b3b4b5b6b7ULL },
    { "rcx", REG_RCX, 0xc0c1c2c3c4c5c6c7ULL }, { "rdx", REG_RDX, 0xd0d1d2d3d4d5d6d7ULL },
    { "rsi", REG_RSI, 0xe0e1e2e3e4e5e6e7ULL }, { "r8", REG_R8, 0x8081828384858687ULL },
    { "r9", REG_R9, 0x9091929394959697ULL },   { "r10", REG_R10, 0x1011121314151617ULL },
    { "r11", REG_R11, 0x2021222324252627ULL },
};

static long page;
static uint8_t *bad;
static int faults, current;
static char report[1024];

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    char *r = report;
    ++faults;
    for (unsigned i = 0; i < sizeof(gprs) / sizeof(gprs[0]); ++i) {
        if ((uint64_t)uc->uc_mcontext.gregs[gprs[i].reg] != gprs[i].value)
            r += sprintf(r, " %s", gprs[i].name);
    }
    if ((uc->uc_mcontext.gregs[REG_EFL] & 0x8d5) != 0x8d5)
        r += sprintf(r, " flags=%llx", uc->uc_mcontext.gregs[REG_EFL] & 0x8d5);
    /* XMM i in the legacy area; bits 255:128 in the XSAVE YMM_Hi128 area. */
    uint8_t *fp = (uint8_t *)uc->uc_mcontext.fpregs;
    int xsave = *(uint32_t *)(fp + 464) == 0x46505853U;
    uint64_t bv = xsave ? *(uint64_t *)(fp + 512) : 0;
    for (int i = 0; i < 16; ++i) {
        uint8_t hi[16] = { 0 };
        if (bv & 4)
            memcpy(hi, fp + 576 + 16 * i, 16);
        if (memcmp(fp + 160 + 16 * i, ymm_init + 32 * i, 16) ||
            (xsave && memcmp(hi, ymm_init + 32 * i + 16, 16)))
            r += sprintf(r, " ymm%d", i);
    }
    if (mprotect(bad, page, PROT_READ | PROT_WRITE) != 0)
        _exit(2);
}

int
main(void)
{
    page = sysconf(_SC_PAGESIZE);
    if (page != 4096)
        return 1;
    uint8_t *map = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED)
        return 1;
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    int failed = 0;
    for (int c = 0; c < (int)(sizeof(cases) / sizeof(cases[0])); ++c) {
        bad = cases[c].far == 2 ? rip_area + page : map + page;
        uint8_t *p = bad - cases[c].before;
        if (cases[c].far == 1)
            p -= 0x7ffffffa;
        memset(map, 0x3c, page);
        memset(rip_area, 0x3c, page);
        mprotect(bad, page, PROT_NONE);
        faults = 0;
        report[0] = 0;
        current = c;
        cases[c].fn(p, ~0ULL);
        mprotect(bad, page, PROT_READ | PROT_WRITE);
        if (faults != 1) {
            printf("FAIL: %s: %d faults\n", cases[c].name, faults);
            ++failed;
        } else if (report[0]) {
            printf("FAIL: %s: context shows temporaries in%s\n", cases[c].name, report);
            ++failed;
        }
    }
    if (failed)
        return 1;
    printf("PASS (%d cases)\n", (int)(sizeof(cases) / sizeof(cases[0])));
    return 0;
}
