#define _GNU_SOURCE
#include <immintrin.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

extern void stream(const void *, void *);

typedef int probe(void *);
static sigjmp_buf resume;
static _Atomic uintptr_t fault_pc;

static void on_fault(int sig, siginfo_t *info, void *context)
{
    fault_pc = ((ucontext_t *)context)->uc_mcontext.gregs[REG_RIP];
    siglongjmp(resume, sig == SIGSEGV && info->si_code == SI_KERNEL &&
               info->si_addr == NULL ? 1 : 2);
}

static int check(probe *move, const char *name, const char *pc, unsigned char *end,
                 int bytes, int guard)
{
    unsigned char *data = end - 128;
    /* The first half is writable even when the second is in the guard page. */
    unsigned char *bad = guard ? end - bytes / 2 : data + bytes / 2;
    if (move(data)) {
        printf("%s changed carry\n", name);
        return 1;
    }
    memset(data, 0x55, 128);
    fault_pc = 0;
    struct sigaction action = { .sa_sigaction = on_fault, .sa_flags = SA_SIGINFO };
    int code = sigsetjmp(resume, 1);
    if (code == 0) {
        if (sigaction(SIGSEGV, &action, NULL) != 0)
            return 1;
        move(bad);
    }
    signal(SIGSEGV, SIG_DFL);
    _mm_mfence();
    int changed = 0;
    for (int i = 0; i < 128; ++i)
        changed += data[i] != 0x55;
    printf("%s %s: %s, RIP %s, %d bytes changed\n", name, guard ? "guard" : "mapped",
           code == 1 ? "SIGSEGV #GP" : code == 2 ? "wrong SIGSEGV cause" : "no fault",
           fault_pc == (uintptr_t)pc ? "matched" : "mismatch", changed);
    return code != 1 || fault_pc != (uintptr_t)pc || changed != 0;
}

#define CASE(name, bytes) do {                                                \
    extern probe name;                                                       \
    extern const char name##_pc[];                                           \
    failures += check(name, #name, name##_pc, mem + page, bytes, 0);         \
    failures += check(name, #name, name##_pc, mem + page, bytes, 1);         \
} while (0)
#define SIZES(op) CASE(op##_xmm, 16); CASE(op##_ymm, 32); CASE(op##_zmm, 64)

int main(void)
{
    _Alignas(64) unsigned char in[128], out[8][64] = { 0 };
    const int lengths[] = { 64, 64, 64, 32, 16, 64, 32, 16 };
    for (int i = 0; i < 128; ++i)
        in[i] = i * 7 + 5;
    stream(in, out);
    for (int i = 0; i < 8; ++i) {
        unsigned char expected[64] = { 0 };
        memcpy(expected, in + 64, lengths[i]);
        if (memcmp(expected, out[i], 64)) {
            printf("mismatch at row %d\n", i);
            return 1;
        }
    }
    long page = sysconf(_SC_PAGESIZE);
    unsigned char *mem = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED || mprotect(mem + page, page, PROT_NONE) != 0)
        return 1;
    int failures = 0;
    SIZES(vmovntdqa);
    SIZES(vmovntdq);
    SIZES(vmovntps);
    SIZES(vmovntpd);
    if (munmap(mem, 2 * page) != 0 || failures)
        return 1;
    puts("non-temporal loads and stores: PASS");
    return 0;
}
