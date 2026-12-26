/* A dirty episode that does not end, and many short ones, which turn the
 * VEX upper-zero marks on for the process once they pass -rw_dirty_blocks
 * blocks or -rw_dirty_pct of the run; check_dirty.sh lowers both. Values
 * must match native before, during and after the switch.
 *   long:  zmm1 keeps a nonzero upper half through 100000 loop iterations.
 *   short: 30000 episodes, each a ZMM write, a VEX write and a read.
 * With no argument both run. Plain C, so the compiler writes no vector
 * register the test does not. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern void zset(const uint8_t *src);
extern void zget(uint8_t *out);
extern void vexw(void);
extern void zspin(int n, const uint8_t *add);

static uint8_t src[64] __attribute__((aligned(64)));
static uint8_t add[64] __attribute__((aligned(64)));

static int
long_episode(void)
{
    uint8_t out[64], want[64];
    zset(src);
    zspin(100000, add);
    zget(out);
    for (int q = 0; q < 8; ++q) {
        uint64_t v, w;
        memcpy(&v, src + 8 * q, 8);
        memcpy(&w, add + 8 * q, 8);
        v += 100000 * w;
        memcpy(want + 8 * q, &v, 8);
    }
    int bad = memcmp(out, want, 64) != 0;
    vexw();
    zget(out);
    for (int j = 32; j < 64; ++j)
        bad |= out[j] != 0;
    printf("long episode: %s\n", bad ? "FAIL" : "sum and VEX write match");
    return bad;
}

static int
short_episodes(void)
{
    uint8_t out[64];
    int bad = 0;
    for (int i = 0; i < 30000; ++i) {
        zset(src);
        vexw();
        zget(out);
        for (int j = 32; j < 64; ++j) {
            if (out[j] != 0) {
                ++bad;
                break;
            }
        }
    }
    printf("short episodes: %s\n", bad ? "FAIL: upper half kept" : "upper half zero");
    return bad;
}

int
main(int argc, char **argv)
{
    for (int i = 0; i < 64; ++i) {
        src[i] = (uint8_t)(0x31 + i);
        add[i] = (uint8_t)(7 * i + 3);
    }
    int bad = 0;
    if (argc < 2 || strcmp(argv[1], "long") == 0)
        bad += long_episode();
    if (argc < 2 || strcmp(argv[1], "short") == 0)
        bad += short_episodes();
    return bad != 0;
}
