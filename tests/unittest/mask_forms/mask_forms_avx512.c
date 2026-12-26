/* Build with make. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SLOTS 64

uint8_t fa[96] __attribute__((aligned(64)));
uint8_t fb[96] __attribute__((aligned(64)));
uint8_t scratch[64] __attribute__((aligned(64)));
uint8_t kbyte = 0xc5;

extern void mask_forms_func(void *a, void *b, uint64_t *masks, void *out);

static uint8_t ref[SLOTS][32];
static int n;

static void
copy(const uint8_t *src, int len)
{
    memset(ref[n], 0, 32);
    memcpy(ref[n++], src, len);
}

static void
masked(const uint8_t *old, const uint8_t *src, int w, uint64_t k, int zero)
{
    for (int i = 0; i < 32; i++)
        ref[n][i] = ((k >> (i / w)) & 1) ? src[i] : zero ? 0 : old[i];
    n++;
}

static void
kres(uint64_t value)
{
    memcpy(ref[n++], &value, 8);
}

static int64_t
element(const uint8_t *p, int w, int uns)
{
    uint64_t value = 0;
    memcpy(&value, p, w);
    if (uns || w == 8)
        return (int64_t)value;
    return (int64_t)(value << (64 - 8 * w)) >> (64 - 8 * w);
}

/* VPCMP: compare x (first source) with y element by element under mask k. */
static uint64_t
cmp(const uint8_t *x, const uint8_t *y, int w, int pred, int uns, uint64_t k)
{
    uint64_t r = 0;
    for (int i = 0; i < 32 / w; i++) {
        int64_t a = element(x + i * w, w, uns), b = element(y + i * w, w, uns);
        int lt = uns ? (uint64_t)a < (uint64_t)b : a < b;
        int res[] = { a == b, lt, lt || a == b, 0, a != b, !lt, !lt && a != b, 1 };
        if (res[pred] && ((k >> i) & 1))
            r |= 1ULL << i;
    }
    return r;
}

int
main(void)
{
    uint64_t m[8] = { 0x5a3c96e1f00f7bd2, 0xa57912348765bcda, 0x0123456789abcdef,
                      0xfedcba9876543216, 0x00000000c3c3a5a5, 0x00000000000000f9,
                      0x8000000000000006, 0x00000000000000b7 };
    static uint8_t out[SLOTS][32];
    const uint64_t all = ~0ULL;
    for (int i = 0; i < 96; i++) {
        fa[i] = 131 * i + 19;
        fb[i] = (i % 19 < 9) ? fa[i] : 73 * i;
    }
    memset(scratch, 0x5a, sizeof(scratch));
    memset(out, 0x99, sizeof(out));
    memset(ref, 0x99, sizeof(ref));
    mask_forms_func(fa, fb, m, out);

    copy(fa + 8, 32);
    copy(fb + 8, 16);
    copy(fa, 32);
    copy(fb + 16, 16);
    copy(fa + 2, 32);
    copy(fb, 32);
    copy(fa, 32);
    copy(fb + 32, 16);
    copy(fa + 32, 32);
    copy(fb + 6, 32);
    copy(fa + 17, 16);
    copy(fa, 32);
    copy(fb, 32);
    copy(fb + 6, 32);
    copy(fa + 32, 32);

    masked(fa, fb, 2, m[1], 0);
    masked(fa, fb, 4, m[2], 1);
    masked(fa, fb, 4, m[3], 0);
    masked(fa, fb, 8, m[4], 0);
    masked(fb, fb, 8, m[5], 1);
    masked(fa, fb, 8, m[6], 1);
    masked(fa, fb, 4, m[7], 1);
    masked(fa, fb, 8, m[1], 0);
    masked(fa, fb + 8, 8, m[2], 0);

    kres(cmp(fa, fb, 4, 4, 0, all));
    kres(cmp(fa, fb, 8, 4, 0, all));
    kres(cmp(fa, fb, 8, 4, 0, m[3]));
    kres(cmp(fa, fb, 2, 0, 0, all));
    kres(cmp(fa, fb, 2, 4, 0, all));
    kres(cmp(fa, fb, 1, 0, 0, all));
    kres(cmp(fa, fb, 1, 4, 0, all));
    kres(cmp(fa, fb, 2, 2, 1, all));
    kres(cmp(fb, fa, 2, 2, 1, all));
    kres(cmp(fa, fb, 4, 4, 0, m[2]));
    kres(cmp(fa, fb, 4, 0, 0, all));
    kres(cmp(fa, fb, 4, 0, 0, all));
    kres(cmp(fa + 32, fb + 32, 1, 0, 0, all));
    kres(cmp(fa + 32, fb + 32, 1, 0, 0, all));
    kres(cmp(fa, fb, 4, 6, 0, m[7]));
    kres(cmp(fa, fb + 8, 8, 5, 1, all));
    kres(cmp(fa, fb, 4, 0, 0, all));
    kres(cmp(fa, fb, 4, 4, 0, all));

    uint64_t k0 = (m[0] << 4) & 0xff, k1 = (m[1] | k0) & 0xff;
    kres((m[1] & 0xffffffff) >> 16);
    kres(k0);
    kres(k1);
    kres(k1 & m[4] & 0xff);
    kres(kbyte);
    kres(k0 >> 4);

    for (int i = 0; i < SLOTS; i++) {
        for (int j = 0; j < 32; j++) {
            if (out[i][j] != ref[i][j]) {
                printf("slot %d byte %d: %02x expected %02x\n", i, j, out[i][j], ref[i][j]);
                return 1;
            }
        }
    }
    puts("PASS");
    return 0;
}
