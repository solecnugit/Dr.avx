#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

extern const char first[], first_load[], first_end[];
extern const char second[], second_load[], second_end[];
typedef int (*func_t)(const int *);
static int value = 391;
static int *guard;
static volatile sig_atomic_t faults;
static uintptr_t fault_pc;

static void
fault(int sig, siginfo_t *info, void *ctx)
{
    greg_t *g = ((ucontext_t *)ctx)->uc_mcontext.gregs;
    if (info->si_addr != guard || (uintptr_t)g[REG_RIP] != fault_pc ||
        (int *)g[REG_RDI] != guard)
        _exit(10);
    g[REG_RDI] = (uintptr_t)&value;
    ++faults;
}

int
main(void)
{
    enum { stride = 128, size = 6144 * stride };
    struct sigaction act = { .sa_sigaction = fault, .sa_flags = SA_SIGINFO };
    size_t page = sysconf(_SC_PAGESIZE);
    guard = mmap(NULL, page, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    char *code = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE,
                      -1, 0);
    if (code == MAP_FAILED || guard == MAP_FAILED || sigaction(SIGSEGV, &act, NULL))
        return 1;

    /* Warm enough distinct targets for the shared trace cache to exceed 1 MiB.
     * The result must not depend on whether the kernel provides huge pages.
     */
    for (int i = 0; i < size; i += stride)
        memcpy(code + i, first, first_end - first);
    if (mprotect(code, size, PROT_READ | PROT_EXEC))
        return 2;
    for (int i = 0; i < size; i += stride) {
        for (int j = 0; j < 12; ++j) {
            if (((func_t)(code + i))(&value) != value + 17)
                return 3;
        }
    }
    char *last = code + size - stride;
    fault_pc = (uintptr_t)last + (first_load - first);
    if (((func_t)last)(guard) != value + 17 || faults != 1)
        return 4;

    /* Invalidate a hot target, then fault at the same app address again. */
    if (mprotect(code + size - page, page, PROT_READ | PROT_WRITE))
        return 5;
    memcpy(last, second, second_end - second);
    if (mprotect(code + size - page, page, PROT_READ | PROT_EXEC))
        return 6;
    fault_pc = (uintptr_t)last + (second_load - second);
    for (int j = 0; j < 12; ++j) {
        if (((func_t)last)(j == 11 ? guard : &value) != value + 29)
            return 7;
    }
    return faults == 2 ? 0 : 8;
}
