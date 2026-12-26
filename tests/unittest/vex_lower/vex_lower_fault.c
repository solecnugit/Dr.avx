#define _GNU_SOURCE
#include <cpuid.h>
#include <inttypes.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

/* A fault in an instruction lowered to VEX must leave the program's own
 * registers, including ZMM16-31 and the zeroed upper halves of earlier
 * writes, in the signal context. Each case's _pre twin stops before the
 * faulting instruction and saves the state to expect. A frame whose ZMM31,
 * which no case touches, lacks its program value does not carry AVX-512
 * state (-rw_no_host_avx512_xstate), so only XMM and YMM are compared then.
 * The state after the retried instruction is hashed; native is the reference. */

#define CASES(X)                                                                         \
    X(f_vvvv_hi, 0) X(f_low, 0) X(f_low_hi, 0) X(f_fma, 0) X(f_fma_low, 0) X(f_ld_hi, 4) \
    X(f_st_hi, 4) X(f_ld_ymm, 16) X(f_st_ymm, 16) X(f_comis, 4) X(f_packed, 16)          \
    X(f_pair, 0) X(f_pair_low, 0) X(f_marks, 0) X(f_marks_hi, 4) X(f_carry_gpr, 0)      \
    X(f_carry_vex, 4) X(f_carry_st, 0) X(f_dead, 0) X(f_reload, 0) X(f_temp, 4)
#define DECL(n, before) extern void n(uint8_t *), n##_pre(uint8_t *);
CASES(DECL)
static const struct {
    const char *name;
    void (*fn)(uint8_t *), (*pre)(uint8_t *);
    int before; /* bytes of the operand before the bad page */
} cases[] = {
#define ROW(n, before) { #n, n, n##_pre, before },
    CASES(ROW)
};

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
extern uint8_t expect[32 * 64];
extern uint64_t expect_flags;
static long page;
static uint8_t *bad;
static int faults;
static char report[512];
static unsigned off[8], size[8];

static uint64_t
fnv(const void *p, size_t n, uint64_t h)
{
    for (size_t i = 0; i < n; ++i)
        h = (h ^ ((const uint8_t *)p)[i]) * 0x100000001b3ULL;
    return h;
}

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
    if (((uc->uc_mcontext.gregs[REG_EFL] ^ expect_flags) & 0x8d5) != 0)
        r += sprintf(r, " flags");
    uint8_t *fp = (uint8_t *)uc->uc_mcontext.fpregs;
    uint64_t bv = *(uint32_t *)(fp + 464) == 0x46505853U ? *(uint64_t *)(fp + 512) : 0;
    static const uint8_t zero[64];
    const uint8_t *hi128 = bv & 4 ? fp + off[2] : zero, *hi256 = bv & 64 ? fp + off[6] : zero,
                  *hi16 = bv & 128 ? fp + off[7] : zero;
    bool avx512 = size[7] != 0 && !memcmp((bv & 128 ? hi16 + 15 * 64 : zero), expect + 31 * 64, 64);
    for (int i = 0; i < 32; ++i) {
        const uint8_t *want = expect + 64 * i;
        bool bad = false;
        if (i < 16) {
            bad = memcmp(fp + 160 + 16 * i, want, 16) || memcmp(bv & 4 ? hi128 + 16 * i : zero, want + 16, 16) ||
                (avx512 && memcmp(bv & 64 ? hi256 + 32 * i : zero, want + 32, 32));
        } else
            bad = avx512 && memcmp(bv & 128 ? hi16 + 64 * (i - 16) : zero, want, 64);
        if (bad)
            r += sprintf(r, " zmm%d", i);
    }
    if (mprotect(bad, page, PROT_READ | PROT_WRITE) != 0)
        _exit(2);
}

/* After the retry, hash every register the case can change. */
extern void store_all(uint8_t *);
__asm__(".text\n.globl store_all\nstore_all:\n"
        ".irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, "
        "23, 24, 25, 26, 27, 28, 29, 30, 31\n vmovdqu64 %zmm\\i, 64*\\i(%rdi)\n.endr\nret\n");

int
main(void)
{
    for (int c = 2; c < 8; ++c) {
        unsigned a, b, cx, d;
        __cpuid_count(0xd, c, a, b, cx, d);
        size[c] = a;
        off[c] = b;
    }
    page = sysconf(_SC_PAGESIZE);
    uint8_t *map = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED)
        return 1;
    bad = map + page;
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    static uint8_t after[2048] __attribute__((aligned(64)));
    for (int c = 0; c < (int)(sizeof(cases) / sizeof(cases[0])); ++c) {
        for (int i = 0; i < 2 * page; ++i)
            map[i] = (uint8_t)(i * 7 + c);
        cases[c].pre(bad - cases[c].before);
        mprotect(bad, page, PROT_NONE);
        faults = 0;
        report[0] = 0;
        cases[c].fn(bad - cases[c].before);
        store_all(after);
        mprotect(bad, page, PROT_READ | PROT_WRITE);
        uint64_t h = fnv(after, sizeof(after), 0xcbf29ce484222325ULL);
        h = fnv(map, 2 * page, h);
        printf("%s faults=%d%s%s after=%016" PRIx64 "\n", cases[c].name, faults,
               report[0] ? " context differs in" : "", report, h);
    }
    return 0;
}
