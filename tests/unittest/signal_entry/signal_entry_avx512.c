#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

/* Linux starts every signal handler with the initial FPU state: zero vector
 * and opmask registers, MXCSR 0x1f80, an empty x87 stack under control word
 * 0x37f. Sigreturn restores the interrupted program's state in full, and a
 * handler that leaves with siglongjmp keeps its own. */

extern void read_state(void *out);
extern void set_state(const void *pattern, uint32_t mxcsr, uint32_t fcw);
extern void trap(void);
extern void trap_with_state(const void *pattern, uint32_t mxcsr, uint32_t fcw, void *before,
                            void *after);
extern void kill_with_state(const void *pattern, uint32_t mxcsr, uint32_t fcw, void *before,
                            void *after, int pid);
extern void clean_fp(void);

typedef struct {
    _Alignas(64) uint8_t b[832];
} state_t;

static uint8_t pattern[3][64];
static const uint32_t mxcsrs[3] = { 0xff81, 0x3fa0, 0x5f84 };
static const uint32_t fcws[3] = { 0x027f, 0x007f, 0x0f7f };
static state_t entry[3], set[3], after_nested;
static sigjmp_buf jump;
static int depth, nest, leave, fails;

/* The registers a handler can see: vectors, opmask, and the FXSAVE fields
 * that hold x87 control, status, tags and registers and MXCSR. The x87
 * instruction and data pointers are left out. */
static int
same(const state_t *a, const state_t *b)
{
    const uint8_t *x = a->b, *y = b->b;
    return memcmp(x, y, 264) == 0 && memcmp(x + 320, y + 320, 5) == 0 &&
        memcmp(x + 320 + 24, y + 320 + 24, 4) == 0 && memcmp(x + 320 + 32, y + 320 + 32, 128) == 0;
}

static void
show(const char *what, const state_t *s, const state_t *want)
{
    const uint8_t *b = s->b, *fx = b + 320;
    printf("%s: zmm1 %02x/%02x zmm2 %02x/%02x zmm17 %02x/%02x ymm3 %02x/%02x ymm4 %02x/%02x "
           "k1 %016llx mxcsr %04x fcw %04x fsw %04x ftw %02x st0 %02x%02x\n",
           what, b[0], b[32], b[64], b[96], b[128], b[160], b[192], b[208], b[224], b[240],
           (unsigned long long)*(uint64_t *)(b + 256), *(uint32_t *)(fx + 24),
           *(uint16_t *)fx, *(uint16_t *)(fx + 2), fx[4], fx[32 + 9], fx[32 + 8]);
    if (!same(s, want)) {
        printf("FAIL: %s\n", what);
        ++fails;
    }
}

static void
on_ill(int sig, siginfo_t *si, void *ctx)
{
    int d = ++depth;
    read_state(&entry[d]);
    set_state(pattern[d], mxcsrs[d], fcws[d]);
    read_state(&set[d]);
    if (d == 1 && nest) {
        trap();
        read_state(&after_nested);
    }
    if (d == 1 && leave) {
        depth = 0;
        siglongjmp(jump, 1);
    }
    if (sig == SIGILL)
        ((ucontext_t *)ctx)->uc_mcontext.gregs[REG_RIP] += 2;
    --depth;
}

int
main(void)
{
    static state_t init, before, after;
    /* The initial state: everything zero except MXCSR and the control word. */
    *(uint16_t *)(init.b + 320) = 0x37f;
    *(uint32_t *)(init.b + 320 + 24) = 0x1f80;
    for (int i = 0; i < 3; ++i)
        memset(pattern[i], 0x3c + 0x37 * i, 64);
    struct sigaction sa = { .sa_sigaction = on_ill, .sa_flags = SA_SIGINFO | SA_NODEFER };
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGUSR1, &sa, NULL);
    /* A trap is delivered at once; a signal sent by a system call arrives
     * when the call returns. */
    for (int c = 0; c < 6; ++c) {
        nest = c % 3 == 1;
        leave = c % 3 == 2;
        printf("%s, %s\n", c < 3 ? "trap" : "kill",
               nest ? "nested" : leave ? "siglongjmp" : "return");
        memset(&after, 0, sizeof(after));
        if (sigsetjmp(jump, 1) == 0) {
            if (c < 3)
                trap_with_state(pattern[0], mxcsrs[0], fcws[0], &before, &after);
            else
                kill_with_state(pattern[0], mxcsrs[0], fcws[0], &before, &after, getpid());
            show("  program before", &before, &before);
            show("  handler entry", &entry[1], &init);
            if (nest) {
                show("  nested entry", &entry[2], &init);
                show("  handler after nested", &after_nested, &set[1]);
            }
            show("  program after", &after, &before);
        } else {
            read_state(&after);
            clean_fp();
            show("  handler entry", &entry[1], &init);
            show("  after siglongjmp", &after, &set[1]);
        }
    }
    puts(fails ? "FAIL" : "PASS");
    return fails != 0;
}
