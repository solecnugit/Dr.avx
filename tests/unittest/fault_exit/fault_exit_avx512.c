#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

/* A program without a SIGSEGV handler dies from the signal of its fault.
 * Each case faults in a child; the parent checks how the child ended. */

extern void load_aligned(const void *p);
extern void store_zmm(void *p);

static _Alignas(64) uint8_t buf[128];

static void
misaligned_load(void)
{
    load_aligned(buf + 8);
}

static void
null_store(void)
{
    store_zmm(NULL);
}

static void
plain_null_store(void)
{
    *(volatile int *)NULL = 1;
}

int
main(void)
{
    static const struct {
        const char *name;
        void (*fn)(void);
    } cases[] = { { "vmovdqa64 misaligned load", misaligned_load },
                  { "vmovdqu64 store to NULL", null_store },
                  { "plain store to NULL", plain_null_store } };
    int fails = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fflush(stdout);
        pid_t pid = fork();
        if (pid == 0) {
            struct rlimit none = { 0, 0 };
            setrlimit(RLIMIT_CORE, &none);
            cases[i].fn();
            _exit(0);
        }
        int status;
        if (pid < 0 || waitpid(pid, &status, 0) != pid)
            return 2;
        int ok = WIFSIGNALED(status) && WTERMSIG(status) == 11;
        if (WIFSIGNALED(status))
            printf("%s: killed by signal %d\n", cases[i].name, WTERMSIG(status));
        else
            printf("%s: exited with %d\n", cases[i].name, WEXITSTATUS(status));
        if (!ok) {
            printf("FAIL: %s\n", cases[i].name);
            ++fails;
        }
    }
    puts(fails ? "FAIL" : "PASS");
    return fails != 0;
}
