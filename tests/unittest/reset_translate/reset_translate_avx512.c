/* A thread suspended in the code cache resumes at the app instruction where
 * it stopped. A worker thread spins in a block of VEX writes and single adds,
 * built before any ZMM write exists. The main thread then runs its first ZMM
 * load, which may change how blocks are built and make DR suspend every
 * thread, for example to reset the cache. If translating the worker's
 * position rebuilds its block differently from the copy in the cache, the
 * worker resumes at the wrong add and its count is off. Each round runs in a
 * fresh child so the ZMM load is always the first. */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

uint64_t spin(uint64_t n);
void zmm_load(uint8_t *buf);

#define N 100000
static uint8_t buf[64] __attribute__((aligned(64)));
static volatile int ready, done;
static volatile long bad;

static void *
worker(void *arg)
{
    while (!done) {
        if (spin(N) != 40 * (uint64_t)N)
            bad++;
        ready = 1;
    }
    return NULL;
}

static int
round_trip(void)
{
    pthread_t t;
    if (pthread_create(&t, NULL, worker, NULL) != 0)
        return 2;
    while (!ready)
        ;
    usleep(20000);
    zmm_load(buf);
    usleep(30000);
    done = 1;
    pthread_join(t, NULL);
    return bad != 0;
}

int
main(void)
{
    for (int i = 0; i < 64; i++)
        buf[i] = 0x5a;
    int failed = 0;
    for (int r = 0; r < 4; r++) {
        fflush(stdout);
        pid_t pid = fork();
        if (pid == 0)
            _exit(round_trip());
        int status;
        if (pid < 0 || waitpid(pid, &status, 0) != pid)
            return 1;
        int rc = WIFEXITED(status) ? WEXITSTATUS(status) : 100 + WTERMSIG(status);
        printf("round %d: %s\n", r, rc == 0 ? "PASS" : rc == 1 ? "FAIL (worker count off)" : "FAIL");
        failed |= rc != 0;
    }
    return failed;
}
