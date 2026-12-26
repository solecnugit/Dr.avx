#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

typedef int perm(const uint16_t *, const uint16_t *, const uint16_t *, uint16_t *, uint32_t);
extern perm t128, i128, t256, i256, t512, i512, alias256, direct128;

int
main(void)
{
    uint16_t a[32], b[32], idx[32], out[32];
    const uint32_t mask = 0x81a56b92;
    const struct {
        perm *fn;
        int words;
        uint32_t active;
        const uint16_t *merge;
    } cases[] = { { t256, 16, ~0u, NULL }, { i256, 16, mask, idx },
                  { t128, 8, mask, a },    { i128, 8, mask, NULL },
                  { t512, 32, mask, NULL }, { i512, 32, mask, idx },
                  { alias256, 16, ~0u, NULL }, { direct128, 8, ~0u, NULL } };
    for (int i = 0; i < 32; i++) {
        a[i] = 0x1200 + 257 * i;
        b[i] = 0xace0 - 151 * i;
    }
    for (int round = 0; round < 64; round++) {
        for (int i = 0; i < 32; i++)
            idx[i] = 0xffc0 | ((round + 13 * i) & 63);
        for (int c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
            const int n = cases[c].words;
            if (cases[c].fn(a, b, idx, out, mask) != 0) {
                printf("case %d clobbered flags or red zone\n", c);
                return 1;
            }
            for (int i = 0; i < 32; i++) {
                int j = idx[i] % (2 * n);
                uint16_t want = j < n ? a[j] : (cases[c].fn == alias256 ? a : b)[j - n];
                if (!(cases[c].active & (1u << i)))
                    want = cases[c].merge == NULL ? 0 : cases[c].merge[i];
                if (i >= n)
                    want = 0;
                if (out[i] != want) {
                    printf("case %d round %d word %d: %04x != %04x\n", c, round, i, out[i], want);
                    return 1;
                }
            }
        }
    }
    puts("vpermt2w and vpermi2w: PASS");
    return 0;
}
