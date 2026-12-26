/* Legacy SSE and VEX GFNI run natively under dravx, so they only need to decode.
 * Each row stores the whole ZMM through EVEX: VEX zeroes bits 128 (or 256) to
 * 511, legacy SSE keeps them. */
#include <inttypes.h>
#include <stdio.h>

#define ROWS 22

extern void gfni_vex(const void *data, void *out);

int main(void)
{
    static uint64_t data[32] __attribute__((aligned(64)));
    for (int j = 0; j < 32; ++j)
        data[j] = 0x9e3779b97f4a7c15ull * (j + 3) ^ (0x0123456789abcdefull >> (j % 5));
    for (int i = 0; i < 16; ++i) {
        uint64_t out[ROWS][8];
        gfni_vex(data, out);
        for (int j = 0; j < ROWS; ++j) {
            printf("%d/%d:", i, j);
            for (int k = 0; k < 8; ++k)
                printf(" %016" PRIx64, out[j][k]);
            putchar('\n');
        }
        for (int j = 0; j < 32; ++j)
            data[j] = data[j] * 6364136223846793005ull + 1442695040888963407ull + j;
    }
    return 0;
}
