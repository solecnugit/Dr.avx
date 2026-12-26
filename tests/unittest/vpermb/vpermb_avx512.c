#include <stdint.h>
#include <stdio.h>

extern void permute(const uint8_t *, const uint8_t *, uint8_t (*)[64], uint64_t);

int main(void)
{
    uint8_t table[128], index[64], out[18][64];
    uint64_t masks[] = { 0, 0x8145c0ff3522a736, UINT64_MAX };
    for (int i = 0; i < 128; ++i)
        table[i] = 7 + i * 17;
    for (int m = 0; m < 3; ++m) {
        for (int n = 0; n < 256; ++n) {
            for (int i = 0; i < 64; ++i)
                index[i] = 37 * i + n;
            permute(table, index, out, masks[m]);
            for (int c = 0; c < 18; ++c) {
                int bytes = 16 << (c / 6), op = c % 3;
                int width = c % 6 >= 3 ? 2 : 1;
                for (int i = 0; i < 64; ++i) {
                    int pos = index[i / width * width] * width + i % width;
                    int size = op == 1 || op == 2 ? 2 * bytes : bytes;
                    int src = pos % size;
                    uint8_t expected = table[src % bytes + (src >= bytes ? 64 : 0)];
                    if (!(masks[m] & (UINT64_C(1) << (i / width))))
                        expected = op == 1 ? index[i] : op == 2 ? table[i] : 0;
                    if (i >= bytes)
                        expected = 0;
                    if (out[c][i] != expected) {
                        printf("case %d mask %d round %d byte %d: %02x != %02x\n",
                               c, m, n, i, out[c][i], expected);
                        return 1;
                    }
                }
            }
        }
    }
    puts("byte and word permutations: PASS");
    return 0;
}
