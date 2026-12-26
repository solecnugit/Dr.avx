#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

extern void copy_words(const void *, void *, size_t, const void *, void *, int);
extern char copy_load[], copy_store[], copy_exit[];
static char *fault_pc;
static uint8_t *guard;
static uint8_t seed[64];
static size_t page;
enum { EXIT_LOOP, RETRY, RELOAD };
static volatile sig_atomic_t faults, retry;

static void
fault(int sig, siginfo_t *info, void *ctx)
{
    ucontext_t *uc = ctx;
    if (info->si_addr != guard || (char *)uc->uc_mcontext.gregs[REG_RIP] != fault_pc || ++faults != 1)
        _exit(2);
    if (retry != EXIT_LOOP) {
        if (mprotect(guard, page, PROT_READ | PROT_WRITE))
            _exit(3);
        if (retry == RELOAD) {
            /* Change the source so only a real reload stores the new byte. */
            ((uint8_t *)uc->uc_mcontext.gregs[REG_RDI])[uc->uc_mcontext.gregs[REG_RAX]] ^= 0xff;
            uc->uc_mcontext.gregs[REG_RIP] = (uintptr_t)copy_load;
        }
        /* The restarted load must mark again, and the handler's own full ZMM
         * write must not leak into the program's state. */
        if (fault_pc == copy_load || retry == RELOAD)
            __asm__ volatile("vmovdqu64 (%0), %%zmm1" : : "r"(seed) : "zmm1", "memory");
    } else {
        /* Observe the last committed ZMM, without retrying the faulting operation. */
        uc->uc_mcontext.gregs[REG_RIP] = (uintptr_t)copy_exit;
    }
}

int
main(void)
{
    page = sysconf(_SC_PAGESIZE);
    uint8_t *mem = mmap(NULL, 3 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED)
        return 1;
    guard = mem + page;
    uint8_t out[64], expected[64];
    memset(seed, 0x9b, sizeof(seed));
    for (size_t i = 0; i < 2 * page; ++i)
        mem[i] = (i * 37 + 11) & 255;
    uint8_t *dst = guard + page;
    struct sigaction sa = { 0 };
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = fault;
    if (sigaction(SIGSEGV, &sa, NULL))
        return 1;
    for (int i = 0; i < 512; ++i) {
        /* Force a fresh translation after the loop has become a trace. */
        if (i == 256 && (mprotect(copy_words, page, PROT_NONE) ||
                         mprotect(copy_words, page, PROT_READ | PROT_EXEC)))
            return 1;
        size_t bytes = 32 * (1 + i % 31);
        memset(dst, 0, bytes + 1);
        copy_words(mem, dst, bytes, seed, out, i % 3);
        memcpy(expected, mem + bytes - 32, 32);
        memset(expected + 32, 0, 32);
        if (memcmp(dst, mem, bytes) || dst[bytes] || memcmp(out, expected, 64))
            return 4;
    }
    for (int store = 0; store <= 1; ++store) {
        for (int n = 0; n < 9; ++n) {
            for (retry = EXIT_LOOP; retry <= (store ? RELOAD : RETRY); ++retry) {
                faults = 0;
                fault_pc = store ? copy_store : copy_load;
                uint8_t *src = store ? mem : guard - 32 * n;
                uint8_t *to = store ? guard - 32 * n : dst;
                int copied = n + (retry != EXIT_LOOP);
                int loaded = copied + (store && retry == EXIT_LOOP);
                if (loaded == 0)
                    memcpy(expected, seed, 64);
                else {
                    memcpy(expected, src + 32 * (loaded - 1), 32);
                    memset(expected + 32, 0, 32);
                }
                if (retry == RELOAD)
                    expected[0] ^= 0xff;
                if (mprotect(guard, page, PROT_NONE))
                    return 1;
                copy_words(src, to, 32 * (n + 1), seed, out, 0);
                if (mprotect(guard, page, PROT_READ | PROT_WRITE))
                    return 1;
                if (faults != 1 || memcmp(out, expected, 64) || memcmp(to, src, 32 * copied)) {
                    printf("bad state: store=%d trip=%d retry=%d\n", store, n, retry);
                    return 5;
                }
            }
        }
    }
    return 0;
}
