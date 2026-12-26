#define _GNU_SOURCE
#include <immintrin.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

/* An access that crosses into an inaccessible page must fault before it
 * changes anything: no destination register part and no byte of memory.
 * The handler then makes the page accessible, so the instruction runs again
 * and its final result must equal a run that never faulted. */

typedef void (*case_fn)(uint8_t *p, uint8_t *out, uint64_t k);
#define CASES(X)                                                                \
    X(ld64, FULL, 64, 1, 1) X(ld64h, FULL, 64, 1, 0) X(st64, FULL, 64, 1, 0)    \
    X(st64h, FULL, 64, 1, 0) X(ld32k, MASK, 64, 4, 1) X(st32k, MASK, 64, 4, 0)  \
    X(st32ky, MASK, 32, 4, 0) X(ld64k, MASK, 64, 8, 1) X(st64k, MASK, 64, 8, 0) \
    X(ld8k, MASK, 64, 1, 1) X(ld8kx, MASK, 16, 1, 1) X(st8k, MASK, 64, 1, 0)    \
    X(st8ky, MASK, 32, 1, 0) X(st8kx, MASK, 16, 1, 0) X(ld16kz, MASK, 64, 2, 0) \
    X(st16k, MASK, 64, 2, 0) X(blend, MASK, 64, 4, 1) X(tern, FULL, 64, 1, 1)   \
    X(paddd, FULL, 64, 1, 1) X(paddk, MASK, 64, 4, 1) X(addps, FULL, 64, 1, 0)  \
    X(cmp, FULL, 64, 1, 0) X(perm, FULL, 64, 1, 1) X(cvt, FULL, 64, 1, 1)       \
    X(zx, FULL, 32, 1, 1) X(pmovdb, FULL, 16, 1, 0) X(cmprs, PACK, 64, 4, 0)    \
    X(cmprsy, PACK, 32, 4, 0) X(expand, PACK, 64, 4, 1) X(kst, FULL, 8, 1, 0)
enum kind { FULL, MASK, PACK };
#define DECL(n, kind, bytes, width, dst1) extern void n(uint8_t *, uint8_t *, uint64_t);
CASES(DECL)
static const struct {
    const char *name;
    case_fn fn;
    enum kind kind;
    int bytes, width, dst1; /* dst1: the destination is register 1 */
} cases[] = {
#define ROW(n, kind, bytes, width, dst1) { #n, n, kind, bytes, width, dst1 },
    CASES(ROW)
};
extern const uint8_t init[192];

static long page;
static uint8_t *map, *bad, *good;
static volatile int faults;
static uint8_t *fault_addr;
static uint8_t snap[256], frame_dst[32];
static int frame_ok;

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    ++faults;
    fault_addr = si->si_addr;
    memcpy(snap, good, sizeof(snap));
    /* The register-1 low YMM: XMM1 from the legacy area, bits 255:128 from
     * the YMM_Hi128 component of the XSAVE area that follows it. */
    uint8_t *fp = (uint8_t *)uc->uc_mcontext.fpregs;
    memcpy(frame_dst, fp + 160 + 16, 16);
    frame_ok = *(uint32_t *)(fp + 464) == 0x46505853U;
    if (frame_ok)
        memcpy(frame_dst + 16, fp + 576 + 16, 16);
    if (mprotect(bad, page, PROT_READ | PROT_WRITE) != 0)
        _exit(2);
}

/* Lowest address of an active byte on the bad page, or NULL. */
static uint8_t *
first_bad(int c, uint8_t *p, uint64_t k)
{
    int w = cases[c].width, n = cases[c].bytes / w;
    int packed = 0;
    for (int e = 0; e < n; ++e) {
        if (cases[c].kind != FULL && !((k >> e) & 1))
            continue;
        uint8_t *at = p + (cases[c].kind == PACK ? packed++ : e) * w;
        for (int b = 0; b < w; ++b) {
            if (at + b >= bad && at + b < bad + page)
                return at + b;
        }
    }
    return NULL;
}

static void
fill(void)
{
    for (long i = 0; i < 3 * page; ++i)
        map[i] = (uint8_t)(i * 7 + 3);
}

int
main(void)
{
    page = sysconf(_SC_PAGESIZE);
    map = mmap(NULL, 3 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED)
        return 1;
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    static const int dists[] = { 4, 16, 32, 48, 60 };
    int bad_count = 0, checked = 0;
    for (int c = 0; c < (int)(sizeof(cases) / sizeof(cases[0])); ++c) {
        int n = cases[c].bytes / cases[c].width;
        uint64_t all = n == 64 ? ~0ULL : (1ULL << n) - 1;
        for (int below = 0; below < 2; ++below) {
            /* below: the bad page lies below the operand's start page. */
            uint8_t *boundary = map + (below ? 1 : 2) * page;
            for (int d = 0; d < 5; ++d) {
                if (dists[d] >= cases[c].bytes)
                    continue;
                uint8_t *p = boundary - dists[d];
                for (int m = 0; m < 3; ++m) {
                    /* A mixed mask, every lane, and only the lanes that fit
                     * entirely on the accessible page. */
                    uint64_t k = m == 1 ? all : 0x5a5a96695a5a9669ULL & all;
                    if (m == 2) {
                        k = 0;
                        for (int e = 0; e < n; ++e) {
                            uint8_t *lo = p + e * cases[c].width;
                            if (below ? lo >= boundary : lo + cases[c].width <= boundary)
                                k |= 1ULL << e;
                        }
                        if (cases[c].kind == PACK)
                            continue;
                    }
                    if (cases[c].kind == FULL && m != 0)
                        continue;
                    bad = below ? map : map + 2 * page;
                    good = below ? boundary : boundary - sizeof(snap);
                    uint8_t ref[192], out[192], ref_mem[3 * 4096], start[sizeof(snap)];
                    fill();
                    cases[c].fn(p, ref, k);
                    memcpy(ref_mem, map, 3 * page);
                    fill();
                    memcpy(start, good, sizeof(snap));
                    uint8_t *expect = first_bad(c, p, k);
                    mprotect(bad, page, PROT_NONE);
                    faults = 0;
                    fault_addr = NULL;
                    frame_ok = 0;
                    cases[c].fn(p, out, k);
                    mprotect(bad, page, PROT_READ | PROT_WRITE);
                    ++checked;
                    char what[96];
                    snprintf(what, sizeof(what), "%s %s page, %d bytes before it, mask %d",
                             cases[c].name, below ? "below" : "above", dists[d], m);
                    /* Masked and compress stores report some active byte on
                     * the faulting page, which one depends on the CPU. */
                    const char *nm = cases[c].name;
                    int store = !strncmp(nm, "st", 2) || !strncmp(nm, "cmprs", 5) ||
                        !strcmp(nm, "pmovdb") || !strcmp(nm, "kst");
                    uintptr_t mask = store && cases[c].kind != FULL ? ~(uintptr_t)(page - 1) : ~(uintptr_t)0;
                    int ok = 1;
                    if (faults != (expect != NULL) ||
                        ((uintptr_t)fault_addr & mask) != ((uintptr_t)expect & mask)) {
                        printf("FAIL: %s: %d faults at %+ld, expected %+ld\n", what, faults,
                               fault_addr ? (long)(fault_addr - boundary) : 0L,
                               expect ? (long)(expect - boundary) : 0L);
                        ok = 0;
                    }
                    if (faults && memcmp(snap, start, sizeof(snap)) != 0) {
                        printf("FAIL: %s: memory changed before the fault\n", what);
                        ok = 0;
                    }
                    if (faults && cases[c].dst1 && memcmp(frame_dst, init, frame_ok ? 32 : 16)) {
                        printf("FAIL: %s: destination changed before the fault\n", what);
                        ok = 0;
                    }
                    if (memcmp(out, ref, 136) || memcmp(map, ref_mem, 3 * page)) {
                        printf("FAIL: %s: wrong result after the retry\n", what);
                        ok = 0;
                    }
                    bad_count += !ok;
                }
            }
        }
    }
    if (bad_count)
        return 1;
    printf("PASS (%d placements)\n", checked);
    return 0;
}
