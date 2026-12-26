#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

extern void exponents(const void *, void *, unsigned, const unsigned *);

int main(void)
{
    const uint64_t data[][8] = {
        { 0x8000000000000000, 0x7f800000ff800000, 0x7f800001ffc12345, 0x8000000100000001,
          0x007fffff80800000, 0x3f800000bf400000, 0x7f7fffffff7fffff, 0xff81234540000000 },
        { 0, 0x8000000000000000, 1, 0x800fffffffffffff, 0x7ff0000000000000,
          0xfff0000000000000, 0xfff0000000000011, 0x7ff8111122223333 },
        { 0x3ff0000000000000, 0x3ff8000000000000, 0x3fe0000000000000, 0x0010000000000000,
          0x7fefffffffffffff, 0xbff0000000000000, 0x4010000000000000, 0xc000000000000000 }
    };
    unsigned masks[] = { 0, 0xffff, 0x54a3, 0x8000, 0xfe };
    uint32_t out[48][17];
    for (int d = 0; d < 3; ++d) {
        for (int m = 0; m < 5; ++m) {
            for (int f = 0; f < 4; ++f) {
                unsigned csr = 0x1f80 | ((f & 1) << 6) | ((f & 2) << 14);
                exponents(data[d], out, masks[m], &csr);
                for (int j = 0; j < 48; ++j) {
                    printf("%d/%d/%d/%d:", d, m, f, j);
                    for (int k = 0; k < 17; ++k)
                        printf(" %08x", out[j][k]);
                    putchar('\n');
                }
            }
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
