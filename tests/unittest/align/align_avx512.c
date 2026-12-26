#include <inttypes.h>
#include <stdio.h>

extern void align_vectors(const void *, void *, uint64_t);

int main(void)
{
    uint8_t input[128];
    uint64_t out[12 * 9][8];
    uint64_t masks[] = { 0, 0xa21fab49fc8705a5, UINT64_MAX };
    for (int i = 0; i < 128; ++i)
        input[i] = i + 1;
    for (int m = 0; m < 3; ++m) {
        align_vectors(input, out, masks[m]);
        for (int i = 0; i < 12 * 9; ++i) {
            printf("%d/%d:", m, i);
            for (int j = 0; j < 8; ++j)
                printf(" %016" PRIx64, out[i][j]);
            putchar('\n');
        }
    }
    return 0;
}
