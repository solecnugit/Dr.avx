#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>

extern uint64_t *spec_forms(const uint64_t *, uint64_t *, unsigned);

/* The unit runner compares every result bit, including the cleared upper
 * lanes, and the accumulated MXCSR flags with native execution. */
int main(void)
{
    uint64_t data[] = {
        0x400400003f800000, 0x80817fff00ff8000, 0x0123456789abcdef, 0xfedcba9876543210,
        0x8000000000000001, 0x7fffffffffffffff, 0xff00ff00ff00ff00, 0x40c00000bf800000,
        0xbfe0000000000000, 0x3ff800007f800001, 0xcafebabedeadbeef, 0xdeadbeef01234567,
        0x1111222233334444, 0x5555666677778888, 0x9999aaaabbbbcccc, 0xddddeeeeffff0000,
        0x0000000000000001, 0x000000000000003f, 0x0000000000000040, 0x0000000000000041,
        0x0007001000020000, 0x000d000f00080006, 0x0002000300000001, 0x00080009000a000b,
    };
    const uint64_t inputs[] = { 0x400400003f800000, 0x43efffffffffffff,
                                0x8000000000000401, 0x7ff000007f800001 };
    const unsigned masks[] = { 0, 0xffffffff, 0x80018082, 0x57134625 };
    enum { ROWS = 41 };
    uint64_t out[ROWS][8];
    for (unsigned i = 0; i < 4; ++i) {
        data[0] = inputs[i];
        _mm_setcsr(0x1f80 | (i << 13));
        uint64_t *end = spec_forms(data, out[0], masks[i]);
        if (end != out[ROWS - 1] + 8)
            return 1;
        printf("%u mxcsr=%x\n", i, _mm_getcsr());
        for (int row = 0; row < ROWS; ++row) {
            printf("%u/%d:", i, row);
            for (int lane = 0; lane < 8; ++lane)
                printf(" %016" PRIx64, out[row][lane]);
            putchar('\n');
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
