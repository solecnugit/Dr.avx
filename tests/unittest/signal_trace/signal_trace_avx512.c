/* A hot AVX-512 loop interrupted by SIGALRM 50 microseconds after each handler
 * run must keep making progress.  Each signal aborts a trace being recorded; if
 * the trace head keeps retrying, the loop spends its time recording instead of
 * running.  The handler re-arms a one-shot timer, so signals cannot pile up
 * however slow delivery is, and gives up after a time budget, so a slow run
 * reports "stopped" rather than timing out.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

long work(const void *src, void *dst, long bytes, long reps, volatile int *stop);

enum { BYTES = 16384, REPS = 40000, PERIOD_US = 50, BUDGET_S = 5 };

static volatile int stop;
static volatile long signals;
static struct timespec start;

static void
arm(void)
{
    struct itimerval it = { { 0, 0 }, { 0, PERIOD_US } };
    setitimer(ITIMER_REAL, &it, NULL);
}

static void
on_alarm(int sig)
{
    struct timespec now;
    (void)sig;
    ++signals;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (now.tv_sec - start.tv_sec > BUDGET_S)
        stop = 1;
    else if (!stop)
        arm();
}

int
main(void)
{
    uint8_t *src = aligned_alloc(64, BYTES), *dst = aligned_alloc(64, BYTES);
    for (long i = 0; i < BYTES; ++i)
        src[i] = i * 7 + 3, dst[i] = 0xee;
    signal(SIGALRM, on_alarm);
    clock_gettime(CLOCK_MONOTONIC, &start);
    arm();
    long done = work(src, dst, BYTES, REPS, &stop);
    stop = 1;
    struct itimerval off = { { 0, 0 }, { 0, 0 } };
    setitimer(ITIMER_REAL, &off, NULL);

    unsigned sum = 0;
    for (long i = 0; i < BYTES; ++i)
        sum = sum * 31 + dst[i];
    if (done == REPS)
        printf("all %d passes done within %d s, dst %08x\n", REPS, BUDGET_S, sum);
    else
        printf("stopped after %d s with %ld of %d passes done\n", BUDGET_S, done, REPS);
    fprintf(stderr, "signals %ld\n", signals);
    return 0;
}
