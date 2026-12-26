/* A fault in a rip-relative EVEX access right after another rip-relative
 * instruction must report the program's RAX, which DR borrows for both when
 * the code cache cannot reach the operands. Run under -no_vm_reserve or
 * -no_vm_base_near_app to make DR borrow it; natively and with a nearby cache
 * it passes trivially. */
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <sys/mman.h>
#include <ucontext.h>

extern char guard[];
void c_plain(void), c_store_load(void), c_compress_mload(void), c_store_compress(void),
    c_bytestore_expand(void), c_kmov_cmp(void), c_dr_compress(void);

static const struct {
    const char *name;
    void (*fn)(void);
} cases[] = {
    { "no rip-relative instruction before", c_plain },
    { "masked store, then load", c_store_load },
    { "compress store, then masked load", c_compress_mload },
    { "masked store, then compress store", c_store_compress },
    { "masked byte store, then expand load", c_bytestore_expand },
    { "kmovw load, then vcmpps", c_kmov_cmp },
    { "DR-only rip-relative add, then compress store", c_dr_compress },
};

static sigjmp_buf jb;
static volatile int faults;
static volatile unsigned long rax;

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    faults++;
    rax = uc->uc_mcontext.gregs[REG_RAX];
    siglongjmp(jb, 1);
}

int
main(void)
{
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigaction(SIGSEGV, &sa, NULL);
    if (mprotect(guard, 4096, PROT_NONE) != 0)
        return 2;
    int bad = 0;
    /* A second pass runs each case from the code cache's existing blocks. */
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
            faults = 0;
            rax = 0;
            if (sigsetjmp(jb, 1) == 0)
                cases[i].fn();
            int ok = faults == 1 && rax == 0x1111111111111111UL;
            bad += !ok;
            if (pass == 1 || !ok)
                printf("%s: %s (faults=%d rax=%#lx)\n", cases[i].name, ok ? "ok" : "BAD",
                       faults, rax);
        }
    }
    printf("%s\n", bad == 0 ? "PASS" : "FAIL");
    return bad != 0;
}
