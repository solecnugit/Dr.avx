#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <ucontext.h>
#include <unistd.h>

extern void load_loop(void), store_loop(void), compare_loop(void), call_loop(void);
extern void direct_loop(void);
extern char direct_site[];
static char altstack[65536];
static volatile sig_atomic_t faults;

static void
fault(int sig, siginfo_t *info, void *ctx)
{
    greg_t *g = ((ucontext_t *)ctx)->uc_mcontext.gregs;
    if (info->si_addr != NULL || g[REG_RIP] != g[REG_R10] || g[REG_RDX] != 0)
        _exit(11);
    if (g[REG_RAX] != 0x100abc09fedcba98LL || g[REG_RCX] != 0x2007654321ca0123LL)
        _exit(12);
    /* INT_MAX + 1, then STC: OF, SF, AF, PF, CF set; ZF clear. */
    if ((g[REG_EFL] & 0x8d5) != 0x895)
        _exit(13);
    if (g[REG_RDI] != (128 - faults) * 1024)
        _exit(14);
    if (g[REG_RIP] == (greg_t)direct_site && g[REG_RSP] != 8)
        _exit(15);
    ++faults;
    g[REG_RIP] = g[REG_R11];
}

int
main(void)
{
    struct sigaction act = { .sa_sigaction = fault, .sa_flags = SA_SIGINFO };
    if (sigaction(SIGSEGV, &act, NULL) != 0)
        return 1;
    void (*loops[])(void) = { load_loop, store_loop, compare_loop, call_loop };
    for (size_t i = 0; i < sizeof(loops) / sizeof(loops[0]); ++i) {
        faults = 0;
        loops[i]();
        if (faults != 128)
            return 2;
    }
    /* The call itself will fault with no usable application stack. */
    stack_t stack = { .ss_sp = altstack, .ss_size = sizeof(altstack) };
    act.sa_flags |= SA_ONSTACK;
    if (sigaltstack(&stack, NULL) != 0 || sigaction(SIGSEGV, &act, NULL) != 0)
        return 3;
    faults = 0;
    direct_loop();
    return faults != 128;
}
