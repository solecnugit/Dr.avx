/* A dirty thread's build of its own block can end in a forged exception:
 * here the thread jumps to an unmapped page and to an undecodable byte, and
 * its handler longjmps out. The build's choice to give its block the VEX
 * upper-zero marks must end with it. Otherwise this thread's next shared
 * block, zset2, gets the marks and so no exit after its ZMM write, and a
 * second thread that runs zset2 and then vexw keeps running unmarked blocks
 * with a nonzero upper half in zmm1. Plain C, so the compiler writes no
 * vector register the test does not. */
#define _GNU_SOURCE
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void zset(const uint8_t *src);
extern void zset2(const uint8_t *src);
extern void zget(uint8_t *out);
extern void vexw(void);

static uint8_t src[64] __attribute__((aligned(64)));
static sigjmp_buf back;

static void
on_fault(int sig)
{
    siglongjmp(back, sig);
}

static const char *
jump_dirty(void (*fn)(void))
{
    zset(src);
    int sig = sigsetjmp(back, 1);
    if (sig == 0) {
        fn();
        return "no fault";
    }
    return sig == SIGSEGV ? "SIGSEGV" : sig == SIGILL ? "SIGILL" : "other signal";
}

static void *
second(void *arg)
{
    uint8_t out[64];
    int *bad = arg;
    for (int i = 0; i < 100; ++i) {
        zset2(src);
        vexw();
        zget(out);
        for (int j = 32; j < 64; ++j) {
            if (out[j] != 0) {
                ++*bad;
                break;
            }
        }
    }
    return NULL;
}

int
main(void)
{
    long page = sysconf(_SC_PAGESIZE);
    uint8_t *none = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    uint8_t *code = mmap(NULL, page, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (none == MAP_FAILED || code == MAP_FAILED)
        return 1;
    code[0] = 0x06; /* push %es, undefined in 64-bit mode */
    code[1] = 0xc3;
    for (int i = 0; i < 64; ++i)
        src[i] = (uint8_t)(0x61 + i);
    struct sigaction sa = { 0 };
    sa.sa_handler = on_fault;
    sa.sa_flags = SA_NODEFER;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    /* vexw's block is built while every upper half is zero. */
    vexw();
    printf("dirty jump to an unmapped page: %s\n", jump_dirty((void (*)(void))none));
    printf("dirty jump to an undecodable byte: %s\n", jump_dirty((void (*)(void))code));
    /* This thread builds zset2's block; the second thread runs it. */
    uint8_t out[64];
    zset2(src);
    vexw();
    zget(out);
    int bad = 0;
    pthread_t t;
    if (pthread_create(&t, NULL, second, &bad) != 0)
        return 1;
    pthread_join(t, NULL);
    printf("second thread after a ZMM write: %s\n", bad == 0 ? "upper half zero" : "FAIL: upper half kept");
    return bad != 0;
}
