#include <inttypes.h>
#include <stdio.h>

extern void shuffle(const void *, void *, uint64_t);

int main(void)
{
    unsigned char in[192];
    uint64_t out[22][8];
    const uint64_t masks[] = { 0, UINT64_MAX, 0x72941c9f5bb2a561, 0xf081c237155a8e92 };
    for (int i = 0; i < 192; ++i)
        in[i] = i * 37 + i / 16;
    for (int i = 0; i < 4; ++i) {
        shuffle(in, out, masks[i]);
        for (int j = 0; j < 22; ++j) {
            printf("%d/%d:", i, j);
            for (int k = 0; k < 8; ++k)
                printf(" %016" PRIx64, out[j][k]);
            putchar('\n');
        }
    }
    return 0;
}
