/* Rip-relative accesses from the code cache to data at the edge of its reach.
 * DR keeps an access rip-relative when every address the cache can occupy
 * reaches the target; otherwise it rewrites it to an absolute address. Under
 * DR this finds the vmcode reservation and runs JIT code against targets
 * reachable from all of it, from only one end, and from neither. Natively, or
 * without a recognizable reservation, it runs whichever targets it can map.
 */
#define _GNU_SOURCE
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define GIB (UINT64_C(1) << 30)
#define MIB (UINT64_C(1) << 20)
#define CODE_GAP MIB

/* The largest run of adjacent anonymous mappings of at least min bytes and
 * at most 2G that holds executable pages: DR's vmcode, whose committed parts
 * carry varying protections. */
static int
find_vmcode(uint64_t min, uintptr_t *lo, uintptr_t *hi)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512];
    uintptr_t run_lo = 0, run_hi = 0;
    int exec = 0, found = 0;
    if (f == NULL)
        return 0;
    while (1) {
        uintptr_t s = 0, e = 0;
        char perms[8] = "", path[256] = "";
        int anon = 0, more = fgets(line, sizeof(line), f) != NULL;
        if (more) {
            sscanf(line, "%" SCNxPTR "-%" SCNxPTR " %7s %*s %*s %*s %255s", &s, &e, perms, path);
            anon = path[0] == '\0';
        }
        /* DR's unreachable heap reservation can sit right below vmcode. */
        if (anon && e - s > 2 * GIB)
            anon = 0;
        if (anon && s == run_hi && run_hi != 0) {
            run_hi = e;
            exec |= perms[2] == 'x';
            continue;
        }
        uint64_t size = run_hi - run_lo;
        if (exec && size >= min && size <= 2 * GIB && (!found || size > *hi - *lo)) {
            *lo = run_lo;
            *hi = run_hi;
            found = 1;
        }
        if (!more)
            break;
        run_lo = anon ? s : 0;
        run_hi = anon ? e : 0;
        exec = anon && perms[2] == 'x';
    }
    fclose(f);
    return found;
}

static void
put32(uint8_t **p, int64_t v)
{
    int32_t d = (int32_t)v;
    memcpy(*p, &d, 4);
    *p += 4;
}

/* Emits an instruction ending in a rip-relative disp32 to target. */
static void
riprel(uint8_t **p, const uint8_t *op, int len, uintptr_t target, int imm)
{
    memcpy(*p, op, len);
    *p += len;
    put32(p, (int64_t)target - (int64_t)((uintptr_t)*p + 4 + imm));
}

typedef uint64_t (*fn_t)(void);

/* Maps data at target and code CODE_GAP below it that reads, writes and
 * takes the address of the data with rip-relative operands. */
static fn_t
build(uintptr_t target)
{
    uint64_t page = sysconf(_SC_PAGESIZE);
    uint64_t *data = mmap((void *)target, page, PROT_READ | PROT_WRITE,
                          MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (data == MAP_FAILED)
        return NULL;
    uint8_t *code = mmap((void *)(target - CODE_GAP), page, PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (code == MAP_FAILED) {
        munmap(data, page);
        return NULL;
    }
    uint8_t *p = code;
    riprel(&p, (const uint8_t[]) { 0x48, 0x8b, 0x05 }, 3, target, 0);         /* mov rax, [T] */
    riprel(&p, (const uint8_t[]) { 0x48, 0x03, 0x05 }, 3, target + 8, 0);     /* add rax, [T+8] */
    riprel(&p, (const uint8_t[]) { 0x48, 0x8d, 0x0d }, 3, target, 0);         /* lea rcx, [T] */
    memcpy(p, (const uint8_t[]) { 0x48, 0x29, 0xc8 }, 3);                      /* sub rax, rcx */
    p += 3;
    riprel(&p, (const uint8_t[]) { 0x48, 0x89, 0x05 }, 3, target + 16, 0);    /* mov [T+16], rax */
    riprel(&p, (const uint8_t[]) { 0x48, 0x83, 0x05 }, 3, target + 32, 1);    /* add qword [T+32], imm8 */
    *p++ = 3;
    riprel(&p, (const uint8_t[]) { 0xf2, 0x0f, 0x10, 0x05 }, 4, target + 24, 0); /* movsd xmm0, [T+24] */
    memcpy(p, (const uint8_t[]) { 0xf2, 0x48, 0x0f, 0x2c, 0xd0, 0x48, 0x01, 0xd0, 0xc3 }, 9);
    /* cvttsd2si rdx, xmm0; add rax, rdx; ret */
    if (mprotect(code, page, PROT_READ | PROT_EXEC) != 0)
        return NULL;
    data[0] = UINT64_C(0x1234567800000000);
    data[1] = target + 77;
    data[3] = 0;
    memcpy(&data[3], &(double) { 1000.75 }, 8);
    data[4] = 0;
    return (fn_t)code;
}

static int verbose;

static int
check(uintptr_t target, const char *name)
{
    fn_t f = build(target);
    if (verbose)
        fprintf(stderr, "%s: %#" PRIxPTR "%s\n", name, target, f == NULL ? " (taken)" : "");
    if (f == NULL)
        return 0; /* the address range is taken */
    uint64_t *data = (uint64_t *)target;
    for (int i = 0; i < 2000; ++i) {
        uint64_t want = UINT64_C(0x1234567800000000) + 77 + 1000;
        if (f() != want || data[2] != want - 1000 || data[4] != 3 * (uint64_t)(i + 1)) {
            printf("%s: wrong result at call %d\n", name, i);
            return 1;
        }
    }
    return 0;
}

/* The executable's own mapping, which DR also requires its code to reach. */
static void
find_exe(uintptr_t *lo, uintptr_t *hi)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512], exe[256], path[256];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    *lo = UINTPTR_MAX;
    *hi = 0;
    exe[n > 0 ? n : 0] = '\0';
    while (f != NULL && fgets(line, sizeof(line), f) != NULL) {
        uintptr_t s, e;
        path[0] = '\0';
        sscanf(line, "%" SCNxPTR "-%" SCNxPTR " %*s %*s %*s %*s %255s", &s, &e, path);
        if (strcmp(path, exe) == 0) {
            *lo = s < *lo ? s : *lo;
            *hi = e > *hi ? e : *hi;
        }
    }
    if (f != NULL)
        fclose(f);
}

/* Whether every anonymous executable mapping outside vmcode and the given
 * JIT arena lies within rel32 reach of target; counts them in *beyond. */
static int
beyond_in_reach(uintptr_t lo, uintptr_t hi, uintptr_t arena, uintptr_t arena_end,
                uintptr_t target, int *beyond)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512], perms[8], path[256];
    int ok = 1;
    *beyond = 0;
    while (f != NULL && fgets(line, sizeof(line), f) != NULL) {
        uintptr_t s, e;
        path[0] = '\0';
        sscanf(line, "%" SCNxPTR "-%" SCNxPTR " %7s %*s %*s %*s %255s", &s, &e, perms, path);
        if (verbose > 1 && path[0] == '\0' && !(s >= lo && e <= hi))
            fprintf(stderr, "  anon %#" PRIxPTR "-%#" PRIxPTR " %s\n", s, e, perms);
        if (path[0] != '\0' || perms[2] != 'x' || (s >= lo && e <= hi) ||
            (s >= arena && e <= arena_end) || (s >= target && e <= target + 4096))
            continue;
        ++*beyond;
        if (verbose)
            fprintf(stderr, "beyond vmcode: %#" PRIxPTR "-%#" PRIxPTR " %s\n", s, e, perms);
        if ((int64_t)(target - s) > INT32_MAX || (int64_t)(e - target) > INT32_MAX) {
            printf("code at %#" PRIxPTR "-%#" PRIxPTR " cannot reach %#" PRIxPTR "\n", s, e,
                   target);
            ok = 0;
        }
    }
    if (f != NULL)
        fclose(f);
    return ok;
}

/* Maps PROT_NONE over every free page in [from, to). */
static void
fill_gaps(uintptr_t from, uintptr_t to)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512];
    uintptr_t gaps[4096][2];
    int n = 0;
    uintptr_t prev = 0;
    while (f != NULL && fgets(line, sizeof(line), f) != NULL && n < 4096) {
        uintptr_t s, e;
        sscanf(line, "%" SCNxPTR "-%" SCNxPTR, &s, &e);
        uintptr_t a = prev > from ? prev : from, b = s < to ? s : to;
        if (a < b) {
            gaps[n][0] = a;
            gaps[n++][1] = b;
        }
        prev = e;
    }
    if (f != NULL)
        fclose(f);
    if (prev < to && n < 4096) {
        gaps[n][0] = prev > from ? prev : from;
        gaps[n++][1] = to;
    }
    for (int i = 0; i < n; ++i) {
        mmap((void *)gaps[i][0], gaps[i][1] - gaps[i][0], PROT_NONE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
    }
}

/* With a small -vm_size (edge.sh), fills vmcode with distinct blocks that
 * all read a target just below vmcode, so DR runs out of vmcode while
 * building one of them and reserves code memory beyond it. The target is
 * accepted, so every such reservation must stay within its reach: with the
 * space below vmcode taken, at the upper edge of the target's window. */
static int
edge(uintptr_t lo, uintptr_t hi, int full)
{
    enum { READERS = 160000, READER = 256, ADDS = 32 };
    const uint64_t span = (uint64_t)READERS * READER;
    uint64_t page = sysconf(_SC_PAGESIZE);
    uintptr_t exe_lo, exe_hi;
    find_exe(&exe_lo, &exe_hi);
    uintptr_t must_lo = exe_lo < lo ? exe_lo : lo;
    /* The first free target below everything DR must reach. */
    uintptr_t target = (must_lo - 64 * MIB) & ~(uintptr_t)(MIB - 1);
    uint64_t *data = MAP_FAILED;
    uint8_t *code = MAP_FAILED;
    for (; hi - target <= 2 * GIB - 64 * MIB; target -= 64 * MIB) {
        data = mmap((void *)target, page, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        code = data == MAP_FAILED ? MAP_FAILED :
            mmap((void *)(target - span), span, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        if (code != MAP_FAILED)
            break;
        if (data != MAP_FAILED)
            munmap(data, page);
    }
    if (verbose)
        fprintf(stderr, "vmcode %#" PRIxPTR "-%#" PRIxPTR " exe %#" PRIxPTR " target %#" PRIxPTR "\n",
                lo, hi, exe_lo, target);
    if (code == MAP_FAILED) {
        puts("ok (no free target in reach)");
        return 0;
    }
    /* Reader k: xor eax, eax; ADDS x add rax, [T]; add rax, k; ret. */
    for (int k = 0; k < READERS; ++k) {
        uint8_t *p = code + (size_t)k * READER;
        memcpy(p, (const uint8_t[]) { 0x31, 0xc0 }, 2);
        p += 2;
        for (int j = 0; j < ADDS; ++j)
            riprel(&p, (const uint8_t[]) { 0x48, 0x03, 0x05 }, 3, target, 0);
        memcpy(p, (const uint8_t[]) { 0x48, 0x05 }, 2);
        memcpy(p + 2, &k, 4);
        p[6] = 0xc3;
    }
    if (mprotect(code, span, PROT_READ | PROT_EXEC) != 0)
        return 1;
    data[0] = 0x5eed;
    /* Occupy the free space below vmcode, so the first gap a reservation
     * finds is the one above it, whose top cannot reach the target. */
    fill_gaps(lo - 2 * GIB, lo);
    /* "edge full": leave no room within reach either, so DR must stop. */
    if (full)
        fill_gaps(hi, target + 2 * GIB);
    for (int k = 0; k < READERS; ++k) {
        uint64_t got = ((uint64_t(*)(void))(code + (size_t)k * READER))();
        if (got != ADDS * 0x5eed + (uint64_t)k) {
            printf("reader %d read the wrong value\n", k);
            return 1;
        }
    }
    int beyond;
    if (!beyond_in_reach(lo, hi, (uintptr_t)code, (uintptr_t)code + span, target, &beyond))
        return 1;
    /* Natively there is no vmcode to outgrow. */
    printf("ok%s\n", beyond > 0 ? "" : " (nothing reserved beyond vmcode)");
    return 0;
}

int
main(int argc, char **argv)
{
    uintptr_t lo, hi;
    int failed = 0;
    verbose = getenv("RIP_REACH_VERBOSE") != NULL ? atoi(getenv("RIP_REACH_VERBOSE")) : 0;
    if (argc > 1 && strcmp(argv[1], "edge") == 0) {
        /* edge.sh pins vmcode and passes its range. */
        const char *pinned = getenv("RIP_REACH_VMCODE");
        if (pinned != NULL && sscanf(pinned, "%" SCNxPTR "-%" SCNxPTR, &lo, &hi) == 2 &&
            find_vmcode(1, &(uintptr_t) { 0 }, &(uintptr_t) { 0 }))
            return edge(lo, hi, argc > 2 && strcmp(argv[2], "full") == 0);
        puts("ok (no vmcode)");
        return 0;
    }
    if (!find_vmcode(256 * MIB, &lo, &hi)) {
        /* Natively, still check the generated code on an arbitrary target. */
        lo = 0x100000000000;
        hi = lo + GIB;
    } else if (verbose)
        fprintf(stderr, "vmcode %#" PRIxPTR "-%#" PRIxPTR "\n", lo, hi);
    uintptr_t half = ((hi - lo) / 2) & ~(uintptr_t)(MIB - 1);
    /* Reachable from all of vmcode, above and below. */
    failed |= check(lo + 2 * GIB - 8 * MIB, "above, all reach");
    failed |= check(hi - 2 * GIB + 8 * MIB, "below, all reach");
    /* Reachable from one end only. */
    failed |= check(lo + 2 * GIB + half, "above, only the high end reaches");
    failed |= check(lo - 2 * GIB + half + CODE_GAP, "below, only the low end reaches");
    /* Reachable from neither end. */
    failed |= check(hi + 2 * GIB + 64 * MIB, "far above");
    puts(failed ? "FAIL" : "ok");
    return failed;
}
