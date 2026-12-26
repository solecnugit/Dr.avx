#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

extern void compare(const void *, const void *, unsigned *);

int main(void)
{
    const uint64_t bits[] = { 0, 0x8000000080000000, 1, 0x3ff000003f800000,
                              0xc0000000c0000000, 0x7ff000007f800000,
                              0x7ff000007f800001, 0x7ff800007fc00001 };
    unsigned out[16];
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            _mm_setcsr(0x1f80);
            compare(&bits[i], &bits[j], out);
            for (int k = 0; k < 16; k += 2)
                printf("%d/%d/%d flags=%x csr=%x\n", i, j, k, out[k] & 0x8d5, out[k + 1]);
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
