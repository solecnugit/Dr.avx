/* A thread whose ZMM upper state is nonzero must not run a block built
 * without the VEX upper-zero marks. vexw's block is first built and entered
 * by indirect branches while every upper half is zero; after a ZMM write the
 * same indirect branches reach vexw again, and its VEX write must still zero
 * the upper half of zmm1. Plain C, so the compiler writes no vector register
 * the test does not. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern void zset(const uint8_t *src);
extern void zget(uint8_t *out);
extern void vexw(void);
extern void via_jmp(void (*fn)(void));

static uint8_t src[64] __attribute__((aligned(64)));
static void (*volatile fp)(void) = vexw;

static int
check(const char *name, int rounds, int jump)
{
    uint8_t out[64];
    int bad = 0;
    for (int i = 0; i < rounds; ++i) {
        zset(src);
        if (jump)
            via_jmp(fp);
        else
            fp();
        zget(out);
        for (int j = 32; j < 64; ++j) {
            if (out[j] != 0) {
                ++bad;
                break;
            }
        }
    }
    printf("%s: %s\n", name, bad == 0 ? "upper half zero" : "FAIL: upper half kept");
    return bad;
}

int
main(void)
{
    uint8_t out[64];
    for (int i = 0; i < 64; ++i)
        src[i] = (uint8_t)(0x41 + i);
    /* Build vexw's block, and the callers', while every upper half is zero. */
    for (int i = 0; i < 1000; ++i) {
        fp();
        via_jmp(fp);
    }
    zget(out);
    int bad = check("indirect call after a ZMM write", 1000, 0);
    bad += check("indirect jump after a ZMM write", 1000, 1);
    zset(src);
    zget(out);
    printf("zmm1 after zset:");
    for (int i = 0; i < 64; ++i)
        printf(" %02x", out[i]);
    printf("\n");
    return bad != 0;
}
