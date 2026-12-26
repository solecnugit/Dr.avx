/* A hot AVX-512 loop becomes a trace, then faults on its last iteration.
 * The fault must report the app instruction and the app registers, which
 * under -store_translations come from the trace's stored translation table.
 */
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

void hot_add(uint64_t *dst, const uint64_t *a, const uint64_t *b, long n);
extern char hot_add_fault[];

#define N 2000
#define QW (N * 8)

static sigjmp_buf env;
static volatile greg_t fault_rip, fault_rcx;

static void
handler(int sig, siginfo_t *info, void *ctx)
{
    ucontext_t *uc = (ucontext_t *)ctx;
    fault_rip = uc->uc_mcontext.gregs[REG_RIP];
    fault_rcx = uc->uc_mcontext.gregs[REG_RCX];
    siglongjmp(env, 1);
}

static uint64_t a[QW], dst[QW];

int
main(void)
{
    long page = sysconf(_SC_PAGESIZE);
    size_t bytes = (QW * 8 + page - 1) / page * page;
    char *region =
        mmap(NULL, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (region == MAP_FAILED || mprotect(region + bytes, page, PROT_NONE) != 0) {
        puts("setup failed");
        return 1;
    }
    /* b ends exactly at the guard page: block N-1 is the last readable one. */
    uint64_t *b = (uint64_t *)(region + bytes) - QW;
    for (int i = 0; i < QW; i++) {
        a[i] = 0x0101010101010101ull * (i % 251) + i;
        b[i] = 0x8000000000000000ull - 3 * (uint64_t)i;
    }

    hot_add(dst, a, b, N); /* warm up: builds the trace */
    for (int i = 0; i < QW; i++) {
        if (dst[i] != a[i] + b[i]) {
            printf("warm-up qword %d: got %llx\n", i, (unsigned long long)dst[i]);
            return 1;
        }
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    memset(dst, 0, sizeof(dst));
    /* Start 10 blocks before the end and run one block too far. */
    if (sigsetjmp(env, 1) == 0) {
        hot_add(dst, a + QW - 80, b + QW - 80, 11);
        puts("no fault");
        return 1;
    }
    if (fault_rip != (greg_t)hot_add_fault || fault_rcx != 1) {
        printf("fault at rip offset %ld rcx %ld, expected offset 0 rcx 1\n",
               (long)(fault_rip - (greg_t)hot_add_fault), (long)fault_rcx);
        return 1;
    }
    for (int i = 0; i < 80; i++) {
        if (dst[i] != a[QW - 80 + i] + b[QW - 80 + i]) {
            printf("faulting call qword %d: got %llx\n", i, (unsigned long long)dst[i]);
            return 1;
        }
    }
    puts("PASS");
    return 0;
}
