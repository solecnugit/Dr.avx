/* A signal that lands in a block with a syscall makes DR unlink the block
 * and, after delivery, link it again. A dirty thread's block must stay
 * unlinked, or its indirect exit reaches the shared trace, built without the
 * VEX upper-zero marks, that it jumps to. Another thread sends
 * signals while this one sets a nonzero upper half in zmm1 and runs that
 * block; the VEX write after the syscall must zero the upper half. Plain C,
 * so the compiler writes no vector register the test does not. */
#define _GNU_SOURCE
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

extern void zset(const uint8_t *src);
extern void zget(uint8_t *out);
extern void vexloop(void);

/* slow_vexw copies n bytes and jumps to vexloop, which takes its count in
 * r9; the syscall leaves r9 and r10 alone. */
static void
run(void *dst, const void *src, size_t n, int count)
{
    register void (*fn)(void) __asm__("r10") = vexloop;
    register long r9 __asm__("r9") = count;
    __asm__ volatile("call slow_vexw"
                     : "+D"(dst), "+S"(src), "+d"(n), "+r"(fn), "+r"(r9)
                     :
                     : "rax", "rcx", "r11", "memory");
}

#define COPY (256 * 1024)

static uint8_t src[64] __attribute__((aligned(64)));
static volatile long signals;
static volatile int stop;

static void
on_usr1(int sig)
{
    ++signals;
}

static void *
sender(void *arg)
{
    pid_t tid = *(pid_t *)arg;
    while (!stop) {
        syscall(SYS_tgkill, getpid(), tid, SIGUSR1);
        usleep(100);
    }
    return NULL;
}

int
main(void)
{
    uint8_t out[64];
    char *a = malloc(COPY), *b = malloc(COPY);
    if (a == NULL || b == NULL)
        return 1;
    memset(a, 1, COPY);
    for (int i = 0; i < 64; ++i)
        src[i] = (uint8_t)(0x51 + i);
    /* While every upper half is zero, build a trace from vexloop's head and
     * enter it from the indirect jump, which then finds it on later jumps. */
    for (int i = 0; i < 1000; ++i)
        run(b, a, 64, 50);

    struct sigaction sa = { 0 };
    sa.sa_handler = on_usr1;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGUSR1, &sa, NULL);
    pid_t tid = (pid_t)syscall(SYS_gettid);
    pthread_t t;
    if (pthread_create(&t, NULL, sender, &tid) != 0)
        return 1;
    int bad = 0;
    for (int i = 0; i < 4000 || signals < 200; ++i) {
        zset(src);
        run(b, a, COPY, 1);
        zget(out);
        for (int j = 32; j < 64; ++j) {
            if (out[j] != 0) {
                ++bad;
                break;
            }
        }
    }
    stop = 1;
    pthread_join(t, NULL);
    printf("signals in a block with a syscall: %s\n", bad == 0 ? "upper half zero" : "FAIL: upper half kept");
    return bad != 0;
}
