#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "dr_api.h"

/* Detach with dr_app_stop_and_cleanup while a vfork child runs and the parent
 * waits in vfork. argv[1] "zmm": another thread does the first ZMM0-15 write
 * once the child runs, so dravx wants its marks reset meanwhile. "late": it
 * does so after the detach began, so the threads held for the reset retry it
 * while detach waits for the vfork. */
static volatile int about, zmm, late, stopped;

static void
nap(long ms)
{
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
        ;
}

static void *
other(void *arg)
{
    while (!about)
        ;
    if (late)
        nap(1000);
    if (zmm)
        __asm__ volatile("vpternlogd $0xff, %%zmm1, %%zmm1, %%zmm1" ::: "xmm1");
    for (int i = 0; i < 30; ++i)
        nap(100);
    return NULL;
}

static void *
detacher(void *arg)
{
    while (!about)
        ;
    nap(500);
    fprintf(stderr, "detaching, managed=%d\n", dr_app_running_under_dynamorio());
    dr_app_stop_and_cleanup();
    stopped = 1;
    fprintf(stderr, "detached, managed=%d\n", dr_app_running_under_dynamorio());
    return NULL;
}

int
main(int argc, char **argv)
{
    late = argc > 1 && strcmp(argv[1], "late") == 0;
    zmm = late || (argc > 1 && strcmp(argv[1], "zmm") == 0);
    dr_app_setup_and_start();
    pthread_t t, d;
    pthread_create(&t, NULL, other, NULL);
    pthread_create(&d, NULL, detacher, NULL);
    pid_t p = vfork();
    if (p == 0) {
        about = 1;
        nap(3000);
        _exit(7);
    }
    int st = 0;
    waitpid(p, &st, 0);
    pthread_join(t, NULL);
    pthread_join(d, NULL);
    fprintf(stderr, "child %d, stopped %d, done\n", WIFEXITED(st) ? WEXITSTATUS(st) : -1,
            stopped);
    return WIFEXITED(st) && WEXITSTATUS(st) == 7 && stopped ? 0 : 1;
}
