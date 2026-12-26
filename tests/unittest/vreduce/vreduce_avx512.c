#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

extern void reduce(const void *, void *, unsigned, const unsigned *);

int main(void)
{
    const uint64_t data[] = {
        0, 0x8000000080000000, 1, 0x800fffff807fffff,
        0x7ff000007f800000, 0xfff00000ff800000, 0x7ff000017f800001, 0xfff80001ffc12345,
        0x3ff000003f800000, 0x3fe000003f000000, 0xc0080000c0400000, 0xbfe80000bf400000,
        0x3e15555530000001, 0xbe155555b0000001, 0x7fefffff7f7fffff, 0x0010000000800000
    };
    const unsigned masks[] = { 0xffff, 0x8211, 0x5482, 0 };
    for (int i = 0; i < 16; ++i) {
        uint64_t a[8];
        for (int k = 0; k < 8; ++k)
            a[k] = data[(i + k) % 16];
        for (int f = 0; f < 16; ++f) {
            unsigned csr = 0x1f84 | ((f & 3) << 13) | ((f & 4) << 4) | ((f & 8) << 12);
            uint32_t out[30][17];
            reduce(a, out, masks[(i + f) % 4], &csr);
            for (int n = 0; n < 30; ++n) {
                printf("%d/%d/%d:", i, f, n);
                for (int k = 0; k < 17; ++k)
                    printf(" %08x", out[n][k]);
                putchar('\n');
            }
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
