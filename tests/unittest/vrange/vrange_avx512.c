#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

extern void range_pair(const void *, const void *, void *, unsigned, const unsigned *);

int main(void)
{
    const uint64_t data[] = {
        0, 0x8000000000000000, 1, 0x800fffff807fffff,
        0x7ff0000000000000, 0xfff0000000000000, 0x7ff000017f800001, 0xfff80001ffc12345,
        0x7ff800017fc10002, 0xfff12345ff812345, 0x3ff000003f800000, 0xbff00000bf800000,
        0x4000000080000000, 0xc000000080000000, 0x7fefffff7f800000, 0x00100000ff800000
    };
    unsigned masks[] = { 0xffff, 0x8211, 0x5482, 0 };
    for (int i = 0; i < 16; ++i) {
        for (int j = 0; j < 16; ++j) {
            uint64_t a[8], b[8];
            for (int k = 0; k < 8; ++k) {
                a[k] = data[(i + k) % 16];
                b[k] = data[(j + k) % 16];
            }
            for (int f = 0; f < 2; ++f) {
                unsigned csr = 0x1fa0 | (f ? 0x8040 : 0);
                uint32_t out[40][17];
                range_pair(a, b, out, masks[(i + j + f) % 4], &csr);
                for (int n = 0; n < 40; ++n) {
                    printf("%d/%d/%d/%d:", i, j, f, n);
                    for (int k = 0; k < 17; ++k)
                        printf(" %08x", out[n][k]);
                    putchar('\n');
                }
            }
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
