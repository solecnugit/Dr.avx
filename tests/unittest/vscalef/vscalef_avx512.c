#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

extern void scale(const void *, const void *, void *, unsigned, const unsigned *);

int main(void)
{
    const uint64_t data[] = {
        0, 0x8000000080000000, 0x7ff000007f800000, 0xfff00000ff800000,
        0x7ff000017f800001, 0xfff80001ffc12345, 1, 0x000fffff007fffff,
        0x7fefffff7f7fffff, 0x0010000000800000, 0x4008000040400000, 0xc0140000c0a00000,
        0x401eabbc409ab301, 0x3faea3cd3eab9876, 0x800fffff807fffff, 0x3ff000003f800000,
        0x7ff0000000000000, 0xfff0000000000000, 0x8000000000000000, 0x8000000000000001
    };
    unsigned masks[] = { 0xffff, 0x5482, 0x8211, 0 };
    for (int i = 0; i < 20; i++) {
        uint64_t a[8], b[8];
        for (int j = 0; j < 20; j++) {
            for (int k = 0; k < 8; k++) {
                a[k] = data[(i + k) % 20];
                b[k] = data[(j + k * 3) % 20];
            }
            for (int f = 0; f < 4; f++) {
                unsigned csr = 0x1f80 | (f << 13) | ((f & 1) << 6) | ((f & 2) << 14);
                uint32_t out[10][17];
                scale(a, b, out, masks[(i + j + f) % 4], &csr);
                for (int n = 0; n < 10; n++) {
                    printf("%d/%d/%d/%d:", i, j, f, n);
                    for (int k = 0; k < 17; k++)
                        printf(" %08x", out[n][k]);
                    putchar('\n');
                }
            }
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
