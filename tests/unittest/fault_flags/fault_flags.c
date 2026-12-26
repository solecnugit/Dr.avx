/* A fault in a rewritten instruction reports the program's flags and
 * registers in the signal context. Four masked stores form one block; the
 * store that straddles a guard page faults, at the first store, where the
 * block's upper-half resolution keeps the flags in RAX, and at later ones.
 * Two flag patterns cover OF and SF as well as ZF, PF and CF. */
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

void run(uint8_t *dst, const uint8_t *src, uint64_t k, int pattern);
extern char st0[], st1[], st2[], st3[];
static char *const st[4] = { st0, st1, st2, st3 };

#define K 0x5a5a96695a5a9669ULL
#define TAG 0x1122334455667788ULL
/* xor sets ZF and PF and stc sets CF (AF is undefined); 0x7f + 1 sets OF,
 * SF and AF. */
static const struct {
    int mask, expect;
} pat[2] = { { 0x8c5, 0x45 }, { 0x8d5, 0x890 } };

static sigjmp_buf env;
static volatile greg_t fault_rip, fault_rax, fault_flags;

static void
handler(int sig, siginfo_t *info, void *ctx)
{
    ucontext_t *uc = (ucontext_t *)ctx;
    fault_rip = uc->uc_mcontext.gregs[REG_RIP];
    fault_rax = uc->uc_mcontext.gregs[REG_RAX];
    fault_flags = uc->uc_mcontext.gregs[REG_EFL];
    siglongjmp(env, 1);
}

int
main(void)
{
    static uint8_t src[256];
    long page = sysconf(_SC_PAGESIZE);
    uint8_t *map = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED || mprotect(map + page, page, PROT_NONE) != 0) {
        puts("setup failed");
        return 1;
    }
    struct sigaction sa = { 0 };
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    for (int i = 0; i < 256; i++)
        src[i] = (uint8_t)(i * 13 + 7);
    int fails = 0;
    static const int at[] = { 0, 1, 3 };
    /* Twice, so the second round runs from the code cache. */
    for (int round = 0; round < 2; round++) {
        for (int p = 0; p < 2; p++) {
            for (int c = 0; c < 3; c++) {
                int n = at[c];
                /* Store n's active bytes 32-63 lie on the guard page. */
                uint8_t *dst = map + page - 32 - 64 * n;
                fault_rip = 0;
                if (sigsetjmp(env, 1) == 0) {
                    run(dst, src, K, p);
                    printf("pattern %d store %d: no fault: FAIL\n", p, n);
                    fails++;
                    continue;
                }
                int flags = (int)(fault_flags & pat[p].mask);
                int ok = (char *)fault_rip == st[n] && fault_rax == (greg_t)TAG &&
                    flags == pat[p].expect;
                printf("pattern %d store %d: rip %s, rax %s, flags %#x (want %#x): %s\n", p, n,
                       (char *)fault_rip == st[n] ? "ok" : "WRONG",
                       fault_rax == (greg_t)TAG ? "ok" : "WRONG", flags, pat[p].expect,
                       ok ? "PASS" : "FAIL");
                fails += !ok;
            }
        }
    }
    return fails != 0;
}
