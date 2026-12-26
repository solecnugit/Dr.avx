#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern void vpternlog_func(void *in, void *out, uint64_t k);

int
main(void)
{
    /* Each bit position supplies its own index as the three truth-table inputs. */
    uint8_t in[192], out[513][64];
    memset(in, 0xf0, 64);
    memset(in + 64, 0xcc, 64);
    memset(in + 128, 0xaa, 64);
    uint64_t k = 0x8b56;
    vpternlog_func(in, out, k);
    for (int i = 0; i < 256; ++i) {
        for (int j = 0; j < 64; ++j) {
            int d = (k >> (j / 4)) & 1 ? i : 0xf0;
            int q = j < 32 && ((k >> (j / 8)) & 1) ? i : 0;
            if (out[2*i][j] != d || out[2*i+1][j] != q) {
                printf("imm %d byte %d: d=%d q=%d\n", i, j, out[2*i][j], out[2*i+1][j]);
                return 1;
            }
        }
    }
    for (int j = 0; j < 64; ++j)
        if (out[512][j] != (j < 16 ? 0xcc : 0))
            return 1;
    puts("PASS");
    return 0;
}
