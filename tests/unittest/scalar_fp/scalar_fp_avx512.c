#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>

extern void scalar_fp(const uint64_t *, const uint64_t *, uint64_t *, unsigned);

int main(void)
{
    const uint64_t patterns[] = {
        0, 0x8000000080000000, 0x3ff000003f800000, 0xc0080000c0400000,
        0x4010000040800000, 0x7ff000007f800001, 0x7ff800007fc00000, 1,
    };
    uint64_t data[24], out[18 * 8];
    for (int i = 0; i < 24; ++i)
        data[i] = UINT64_C(0x123456789abcde00) + i;
    for (int i = 0; i < 8; ++i) {
        data[0] = patterns[i];
        data[8] = patterns[7 - i];
        for (unsigned m = 0; m < 4; ++m) {
            unsigned csr = 0x1f80 | (m >= 2 ? 0x8040 : 0);
            _mm_setcsr(csr);
            scalar_fp(data, (m & 1) ? data + 8 : NULL, out, 0xfffe | m);
            if (!(m & 1) && _mm_getcsr() != csr) {
                puts("inactive lane changed MXCSR");
                return 1;
            }
            printf("mxcsr=%x\n", _mm_getcsr());
            for (int j = 0; j < 18 * 8; ++j)
                printf("%016" PRIx64 "\n", out[j]);
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
