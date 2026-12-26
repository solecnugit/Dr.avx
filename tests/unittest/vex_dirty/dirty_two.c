/* One thread stays dirty in a long loop of ZMM adds while another runs VEX
 * writes and full ZMM reads without ever writing a ZMM register. The second
 * thread's upper halves stay zero, so it keeps running the shared blocks
 * without the VEX upper-zero marks, and both threads' values must match
 * native. Plain C, so the compiler writes no vector register the test does
 * not. */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern void zset(const uint8_t *src);
extern void zget(uint8_t *out);
extern void vexw(void);
extern void zspin(int n, const uint8_t *add);

static uint8_t src[64] __attribute__((aligned(64)));
static uint8_t add[64] __attribute__((aligned(64)));
static volatile int started, done;

static void *
clean(void *arg)
{
    uint8_t out[64];
    int *bad = arg;
    started = 1;
    while (!done) {
        vexw();
        zget(out);
        for (int j = 0; j < 64; ++j) {
            if (j >= 32 && out[j] != 0) {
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
    uint8_t out[64];
    for (int i = 0; i < 64; ++i) {
        src[i] = (uint8_t)(0x11 + i);
        add[i] = (uint8_t)(5 * i + 7);
    }
    int bad = 0;
    pthread_t t;
    if (pthread_create(&t, NULL, clean, &bad) != 0)
        return 1;
    while (!started)
        ;
    zset(src);
    zspin(30000, add);
    zget(out);
    done = 1;
    pthread_join(t, NULL);
    /* 30000 * add[i] added to each qword of src, wrapping. */
    uint8_t want[64];
    for (int q = 0; q < 8; ++q) {
        uint64_t v, w;
        memcpy(&v, src + 8 * q, 8);
        memcpy(&w, add + 8 * q, 8);
        v += 30000 * w;
        memcpy(want + 8 * q, &v, 8);
    }
    printf("dirty thread's ZMM loop: %s\n", memcmp(out, want, 64) == 0 ? "sum matches" : "FAIL");
    printf("clean thread's VEX writes: %s\n", bad == 0 ? "upper half zero" : "FAIL: upper half kept");
    return bad != 0 || memcmp(out, want, 64) != 0;
}
