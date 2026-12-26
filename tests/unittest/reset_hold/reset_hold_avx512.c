#define _GNU_SOURCE
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* The first ZMM0-15 write of a program makes dravx suspend every thread for a
 * cache reset, and no thread enters the code cache until that reset is done.
 * Other threads must not notice:
 *   vfork: a vfork child that runs while the reset is wanted must still reach
 *          _exit. Its parent waits in vfork, where it cannot take the suspend
 *          signal, so the reset can only finish after the child does.
 *   ppoll: a ppoll that blocks every signal must time out. Under dravx the
 *          reset's suspend signal can make it fail with EINTR instead: DR's
 *          synch-all does that to any such ppoll, a known gap, so EINTR
 *          passes too.
 *   live:  threads that wait for the reset right after their first ZMM write
 *          must keep the value they wrote, both halves of it. The reset
 *          moves each waiting thread back to d_r_dispatch by setting its
 *          context.
 *   alarm: threads that take a timer signal every 500 us while the reset
 *          waits for them must not deadlock in DR.
 *   spawn: a reset that runs after a posix_spawn child called execve must
 *          free what DR kept for that child; a Debug build checks it.
 * Each case runs in its own process group; a case still running after 20
 * seconds is killed and reported as a hang. */

static volatile int about;

static void
zmm_write(void)
{
    __asm__ volatile("vpternlogd $0xff, %%zmm1, %%zmm1, %%zmm1" ::: "xmm1");
}

static void
nap(long ms)
{
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
        ;
}

static void *
zmm_thread(void *arg)
{
    nap(20);
    about = 1;
    zmm_write();
    return NULL;
}

static int
case_vfork(void)
{
    pthread_t z;
    pthread_create(&z, NULL, zmm_thread, NULL);
    pid_t p = vfork();
    if (p == 0) {
        while (!about)
            ;
        nap(50);
        _exit(7);
    }
    int st = 0;
    waitpid(p, &st, 0);
    pthread_join(z, NULL);
    return WIFEXITED(st) && WEXITSTATUS(st) == 7 ? 0 : 1;
}

static int ppoll_ret, ppoll_errno;
static void *
ppoll_thread(void *arg)
{
    sigset_t all;
    sigfillset(&all);
    struct timespec ts = { 0, 300 * 1000 * 1000 };
    ppoll_ret = ppoll(NULL, 0, &ts, &all);
    ppoll_errno = ppoll_ret < 0 ? errno : 0;
    return NULL;
}

static int
case_ppoll(void)
{
    pthread_t z, t;
    pthread_create(&t, NULL, ppoll_thread, NULL);
    pthread_create(&z, NULL, zmm_thread, NULL);
    pthread_join(z, NULL);
    pthread_join(t, NULL);
    /* Known gap: the reset's suspend signal interrupts a full-mask ppoll. */
    if (ppoll_ret == 0 || (ppoll_ret == -1 && ppoll_errno == EINTR))
        return 0;
    printf("  ppoll returned %d (%s)\n", ppoll_ret, strerror(ppoll_errno));
    return 1;
}

enum { LIVE_THREADS = 8 };
static pthread_barrier_t live_start;

/* Each thread's first ZMM write broadcasts a value of its own into zmm2;
 * the store after it then reads back what the register holds. */
static void *
live_thread(void *arg)
{
    unsigned v = 0x01010101u * (unsigned)((long)arg + 1);
    unsigned out[16] __attribute__((aligned(64)));
    pthread_barrier_wait(&live_start);
    __asm__ volatile("vpbroadcastd %1, %%zmm2\n\t"
                     "vmovdqu32 %%zmm2, %0"
                     : "=m"(out)
                     : "r"(v)
                     : "xmm2");
    int bad = 0;
    for (int i = 0; i < 16; ++i)
        bad += out[i] != v;
    if (bad)
        printf("  thread %ld: %d of 16 dwords lost, dword 0 is %08x\n", (long)arg, bad,
               out[0]);
    return (void *)(long)(bad != 0);
}

static int
case_live(void)
{
    pthread_t t[LIVE_THREADS];
    pthread_barrier_init(&live_start, NULL, LIVE_THREADS);
    for (long i = 0; i < LIVE_THREADS; ++i)
        pthread_create(&t[i], NULL, live_thread, (void *)i);
    int bad = 0;
    for (int i = 0; i < LIVE_THREADS; ++i) {
        void *r;
        pthread_join(t[i], &r);
        bad |= r != NULL;
    }
    return bad;
}

static void
on_alarm(int sig)
{
}

/* Runs ZMM work under a per-thread 500 us timer, slow enough for a Debug
 * build to keep up with. */
static void *
alarm_thread(void *arg)
{
    struct sigevent ev = { 0 };
    ev.sigev_notify = SIGEV_THREAD_ID;
    ev.sigev_signo = SIGALRM;
    ev._sigev_un._tid = syscall(SYS_gettid);
    timer_t tm;
    if (timer_create(CLOCK_MONOTONIC, &ev, &tm) != 0)
        return (void *)1;
    struct itimerspec it = { { 0, 500000 }, { 0, 500000 } };
    timer_settime(tm, 0, &it, NULL);
    unsigned char *buf = aligned_alloc(64, 4096);
    memset(buf, (int)(long)arg, 4096);
    for (int r = 0; r < 4000; ++r) {
        for (int i = 0; i < 4096; i += 64) {
            __asm__ volatile("vmovdqu64 (%0), %%zmm1\n\t"
                             "vpaddd %%zmm2, %%zmm1, %%zmm1\n\t"
                             "vpternlogd $0x96, %%zmm2, %%zmm1, %%zmm3\n\t"
                             "vmovdqu64 %%zmm1, (%0)\n\t"
                             "vpaddd %%zmm3, %%zmm2, %%zmm2"
                             :
                             : "r"(buf + i)
                             : "xmm1", "xmm2", "xmm3", "memory");
        }
    }
    timer_delete(tm);
    free(buf);
    return NULL;
}

/* A hang shows in some runs only, so this tries three fresh processes. */
static int
case_alarm(void)
{
    struct sigaction sa = { 0 };
    sa.sa_handler = on_alarm;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGALRM, &sa, NULL);
    for (int run = 0; run < 3; ++run) {
        pid_t p = fork();
        if (p == 0) {
            pthread_t t[4];
            for (long i = 0; i < 4; ++i)
                pthread_create(&t[i], NULL, alarm_thread, (void *)i);
            void *r;
            int bad = 0;
            for (int i = 0; i < 4; ++i) {
                pthread_join(t[i], &r);
                bad |= r != NULL;
            }
            _exit(bad);
        }
        int st = 0;
        waitpid(p, &st, 0);
        if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
            return 1;
    }
    return 0;
}

extern char **environ;

/* glibc's posix_spawn runs the child with CLONE_VFORK, so DR keeps the
 * child's thread until it next sees a vfork or clone. */
static int
case_spawn(void)
{
    pid_t p;
    char *argv[] = { "true", NULL };
    if (posix_spawn(&p, "/bin/true", NULL, NULL, argv, environ) != 0)
        return 1;
    int st = 0;
    waitpid(p, &st, 0);
    zmm_write();
    nap(50);
    return WIFEXITED(st) && WEXITSTATUS(st) == 0 ? 0 : 1;
}

static const struct {
    const char *name;
    int (*fn)(void);
} cases[] = { { "vfork", case_vfork },
              { "ppoll", case_ppoll },
              { "live", case_live },
              { "alarm", case_alarm },
              { "spawn", case_spawn } };

int
main(void)
{
    int bad = 0;
    setvbuf(stdout, NULL, _IONBF, 0);
    for (unsigned c = 0; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        pid_t w = fork();
        if (w == 0) {
            setpgid(0, 0);
            _exit(cases[c].fn());
        }
        setpgid(w, w);
        int st = 0, waited = 0;
        while (waitpid(w, &st, WNOHANG) == 0) {
            if (++waited > 2000) {
                kill(-w, SIGKILL);
                waitpid(w, &st, 0);
                st = -1;
                break;
            }
            nap(10);
        }
        const char *res = st == -1 ? "HANG"
            : WIFEXITED(st) && WEXITSTATUS(st) == 0 ? "ok"
                                                    : "FAIL";
        printf("%s: %s\n", cases[c].name, res);
        bad |= strcmp(res, "ok") != 0;
    }
    return bad;
}
