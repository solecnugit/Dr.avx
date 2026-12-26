/* EVEX vpmaddwd with a memory source whose displacement is a compressed
 * disp8 (scaled by the vector length). Reading from the wrong offset gives
 * different products, so every dword is checked against a scalar reference.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void (*madd_fn)(int32_t *out, const int16_t *a, const int16_t *base, uint64_t k);
void madd_z(int32_t *, const int16_t *, const int16_t *, uint64_t);
void madd_z_merge(int32_t *, const int16_t *, const int16_t *, uint64_t);
void madd_y_hi(int32_t *, const int16_t *, const int16_t *, uint64_t);
void madd_x_zero(int32_t *, const int16_t *, const int16_t *, uint64_t);

static const struct {
    const char *name;
    madd_fn fn;
    int bytes; /* vector length; the memory operand is at base + bytes */
    int mask;  /* 0 none, 1 merge, 2 zero */
} tests[] = {
    { "zmm", madd_z, 64, 0 },
    { "zmm{k1}", madd_z_merge, 64, 1 },
    { "ymm17", madd_y_hi, 32, 0 },
    { "xmm{k2}{z}", madd_x_zero, 16, 2 },
};

int
main(void)
{
    static int16_t a[32], base[64];
    static int32_t out[16], expect[16];
    static const uint64_t masks[] = { 0xa5c3, 0x0001, 0x8000, 0x7ffe };
    int fails = 0;
    for (int i = 0; i < 64; i++)
        base[i] = (int16_t)(i * 1237 - 30000);
    base[16] = base[17] = base[32] = base[33] = INT16_MIN;
    for (int i = 0; i < 32; i++)
        a[i] = (int16_t)(7 - i * 977);
    a[0] = a[1] = INT16_MIN;
    for (unsigned t = 0; t < sizeof(tests) / sizeof(tests[0]); t++) {
        for (unsigned m = 0; m < sizeof(masks) / sizeof(masks[0]); m++) {
            int n = tests[t].bytes / 4;
            const int16_t *b = base + tests[t].bytes / 2;
            for (int i = 0; i < 16; i++)
                out[i] = expect[i] = 0x11110000 + i;
            for (int i = 0; i < n; i++) {
                int32_t v = (int32_t)((uint32_t)(a[2 * i] * b[2 * i]) +
                                      (uint32_t)(a[2 * i + 1] * b[2 * i + 1]));
                if (tests[t].mask == 0 || (masks[m] >> i & 1))
                    expect[i] = v;
                else if (tests[t].mask == 2)
                    expect[i] = 0;
            }
            tests[t].fn(out, a, base, masks[m]);
            for (int i = 0; i < n; i++) {
                if (out[i] != expect[i]) {
                    printf("%s mask %llx dword %d: got %08x expected %08x\n", tests[t].name,
                           (unsigned long long)masks[m], i, out[i], expect[i]);
                    fails++;
                    break;
                }
            }
        }
    }
    if (fails)
        return 1;
    puts("PASS");
    return 0;
}
