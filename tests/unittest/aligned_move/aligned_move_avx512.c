#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>

typedef int probe(void *, uint64_t);
static sigjmp_buf resume;
static _Atomic uintptr_t fault_pc;

static void
on_fault(int sig, siginfo_t *info, void *context)
{
    fault_pc = ((ucontext_t *)context)->uc_mcontext.gregs[REG_RIP];
    siglongjmp(resume, info->si_code == SI_KERNEL && info->si_addr == NULL ? 1 : 2);
}

static int
check(probe *move, const char *name, const char *pc, int bytes, int width, int masked)
{
    static _Alignas(64) unsigned char data[128];
    struct sigaction action = { .sa_sigaction = on_fault, .sa_flags = SA_SIGINFO };
    int lanes = bytes / width;
    uint64_t last = 1ULL << (lanes - 1);
    /* Both AVX2 halves of a ZMM would accept this address. */
    unsigned char *bad = data + bytes / 2;
    if (move(data, last) || (masked && move(bad, last << 1))) {
        printf("%s changed carry\n", name);
        return 1;
    }
    memset(data, 0x55, sizeof(data));
    switch (sigsetjmp(resume, 1)) {
    case 0:
        sigaction(SIGSEGV, &action, NULL);
        move(bad, last);
        signal(SIGSEGV, SIG_DFL);
        printf("%s missing SIGSEGV\n", name);
        return 1;
    case 2:
        signal(SIGSEGV, SIG_DFL);
        printf("%s wrong SIGSEGV cause\n", name);
        return 1;
    }
    signal(SIGSEGV, SIG_DFL);
    if (fault_pc != (uintptr_t)pc) {
        printf("%s wrong RIP: %p expected %p\n", name, (void *)fault_pc, (void *)pc);
        return 1;
    }
    for (int i = 0; i < sizeof(data); ++i) {
        if (data[i] != 0x55) {
            printf("%s wrote before faulting\n", name);
            return 1;
        }
    }
    return 0;
}

#define CASE(name, bytes, width, masked) do {                    \
    extern probe name;                                           \
    extern const char name##_pc[];                               \
    failures += check(name, #name, name##_pc, bytes, width, masked); \
} while (0)
#define FORMS(op, vl, bytes, width)                              \
    CASE(op##_##vl##_load, bytes, width, 1);                    \
    CASE(op##_##vl##_store, bytes, width, 1);                   \
    CASE(op##_##vl##_plain_load, bytes, width, 0);              \
    CASE(op##_##vl##_plain_store, bytes, width, 0)
#define SIZES(op, width)                                        \
    FORMS(op, xmm, 16, width);                                  \
    FORMS(op, ymm, 32, width);                                  \
    FORMS(op, zmm, 64, width)

int
main(void)
{
    int failures = 0;
    SIZES(vmovaps, 4);
    SIZES(vmovapd, 8);
    SIZES(vmovdqa32, 4);
    SIZES(vmovdqa64, 8);
    if (failures)
        return 1;
    puts("PASS");
    return 0;
}
