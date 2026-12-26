#include <stdio.h>
#include <string.h>

extern void vector_lane(const void *, void *, unsigned);

int main(void)
{
    unsigned char in[128], out[16][5][64];
    for (int i = 0; i < 128; ++i)
        in[i] = i + 1;
    for (unsigned mask = 0; mask <= 0xffff; mask += 257) {
        memset(out, 255, sizeof(out));
        vector_lane(in, out, mask);
        for (int n = 0; n < 16; ++n) {
            int chunk = n < 12 ? 16 : 32;
            int width = n < 6 || n == 12 || n == 13 ? 4 : 8;
            int vl = n < 12 && n % 3 == 0 ? 32 : 64;
            int start = n < 12 && n % 3 == 1 ? 32 : vl - chunk;
            for (int i = 0; i < 64; ++i) {
                int active = mask & (1U << (i / width));
                int inserted = i >= start && i < start + chunk ? in[64 + i - start] : in[i];
                int extracted = i < chunk && active ? in[start + i] : 0;
                int expected[] = { i >= vl ? 0 : active ? inserted : in[64 + i],
                                   i < vl && active ? inserted : 0, extracted,
                                   i < chunk && active ? extracted : 255,
                                   i >= chunk ? 0 : active ? extracted : in[i] };
                for (int row = 0; row < 5; ++row) {
                    if (out[n][row][i] != expected[row]) {
                        printf("case %d row %d byte %d mask %#x: got %d expected %d\n",
                               n, row, i, mask, out[n][row][i], expected[row]);
                        return 1;
                    }
                }
            }
        }
    }
    puts("vector inserts and extracts: PASS");
    return 0;
}
