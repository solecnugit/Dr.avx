#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>

extern int round_scale(const void *, const void *, void *, unsigned);

int main(void)
{
    const uint64_t bits[] = {
        0, 0x8000000080000000, 1, 0x8000000000000001, 0x3fe280003fc9999a,
        0xc0036666c0233333, 0x7fefffff7f7fffff, 0x7ff000007f800000,
        0x7ff000007f800001, 0xfff80000ffc00001, 0x0010000000800000,
        0x800fffff807fffff, 0x403100003fc00000, 0x3f0000003f000000,
    };
    uint64_t in[24], out[80];
    for (int i = 0; i < 14; ++i) {
        for (int j = 0; j < 24; ++j)
            in[j] = bits[(i + j) % 14];
        for (int m = 0; m < 8; ++m) {
            unsigned mask = m == 0 ? 0 : m == 1 ? 0xffff : 0xe936 ^ m;
            _mm_setcsr(0x1f80 | ((m % 4) << 13) | (m >= 4 ? 0x8040 : 0));
            if (round_scale(in, mask ? in : NULL, out, mask)) {
                puts("red zone corrupted");
                return 1;
            }
            printf("case %d/%d csr=%x\n", i, m, _mm_getcsr());
            for (int j = 0; j < 80; ++j)
                printf("%016" PRIx64 "\n", out[j]);
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
