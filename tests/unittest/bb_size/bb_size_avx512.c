/* Sixteen byte-masked ZMM stores in a row: each rewrites to more than 4 KB,
 * so the block must be cut to fit the 64 KB fragment limit. A fault in
 * either part is translated by rebuilding that block, which must stop at
 * the same store: the handler checks the faulting store, RAX, the faulting
 * page, and that only the earlier stores changed memory.
 */
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

void run16(uint8_t *dst, const uint8_t *src, uint64_t k, uint64_t tag);
extern char st0[], st1[], st2[], st3[], st4[], st5[], st6[], st7[], st8[], st9[], st10[],
    st11[], st12[], st13[], st14[], st15[];
static char *const st[16] = { st0, st1, st2,  st3,  st4,  st5,  st6,  st7,
                              st8, st9, st10, st11, st12, st13, st14, st15 };

#define K 0x5a5a96695a5a9669ULL
#define TAG 0x1122334455667788ULL

static sigjmp_buf env;
static volatile greg_t fault_rip, fault_rax;
static void *volatile fault_addr;

static void
handler(int sig, siginfo_t *info, void *ctx)
{
    ucontext_t *uc = (ucontext_t *)ctx;
    fault_rip = uc->uc_mcontext.gregs[REG_RIP];
    fault_rax = uc->uc_mcontext.gregs[REG_RAX];
    fault_addr = info->si_addr;
    siglongjmp(env, 1);
}

static uint8_t src[1024], expect[4096];

/* What the first n stores leave in a page of fill bytes. */
static void
emulate(int off, int n)
{
    memset(expect, 0xcc, sizeof(expect));
    for (int i = 0; i < n; i++) {
        for (int e = 0; e < 64; e++) {
            if ((K >> e) & 1)
                expect[off + 64 * i + e] = src[64 * i + e];
        }
    }
}

int
main(void)
{
    long page = sysconf(_SC_PAGESIZE);
    uint8_t *map = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED || page != 4096 || mprotect(map + page, page, PROT_NONE) != 0) {
        puts("setup failed");
        return 1;
    }
    struct sigaction sa = { 0 };
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    for (int i = 0; i < 1024; i++)
        src[i] = (uint8_t)(i * 13 + 7);
    int failed = 0;

    memset(map, 0xcc, page);
    run16(map, src, K, TAG);
    emulate(0, 16);
    int ok = memcmp(map, expect, page) == 0;
    printf("no fault: memory %s\n", ok ? "ok" : "WRONG");
    failed |= !ok;

    /* Store n straddles the guard page: its active bytes 32-63 fault. */
    static const int at[] = { 0, 3, 7, 8, 12, 15 };
    for (int c = 0; c < 6; c++) {
        int n = at[c], off = (int)page - 32 - 64 * n;
        memset(map, 0xcc, page);
        fault_rip = 0;
        if (sigsetjmp(env, 1) == 0) {
            run16(map + off, src, K, TAG);
            printf("store %d: no fault\n", n);
            failed = 1;
            continue;
        }
        int which = -1;
        for (int i = 0; i < 16; i++) {
            if ((char *)fault_rip == st[i])
                which = i;
        }
        emulate(off, n);
        /* Hardware reports some address on the guard page, not
         * necessarily the first active byte there. */
        int addr_ok = ((uintptr_t)fault_addr & -(uintptr_t)page) == (uintptr_t)(map + page);
        int mem_ok = memcmp(map, expect, page) == 0;
        int rax_ok = fault_rax == (greg_t)TAG;
        printf("store %d: fault at store %d, addr %s, rax %s, memory %s\n", n, which,
               addr_ok ? "ok" : "WRONG", rax_ok ? "ok" : "WRONG", mem_ok ? "ok" : "WRONG");
        failed |= which != n || !addr_ok || !rax_ok || !mem_ok;
    }
    puts(failed ? "FAILED" : "PASSED");
    return failed;
}
