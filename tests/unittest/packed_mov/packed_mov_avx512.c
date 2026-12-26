#include <stdio.h>
#include <string.h>

extern void packed_mov(const void *, void *, unsigned, void *);

int main(void)
{
    _Alignas(64) unsigned char in[128], out[36][64];
    unsigned mask = 0xb4a6;
    for (int i = 0; i < 128; ++i)
        in[i] = i + 1;
    memset(out, 255, sizeof(out));
    packed_mov(in, out, mask, NULL);
    for (int row = 0; row < 36; ++row) {
        int vl = 16 << (row / 12);
        int width = row % 12 < 6 ? 8 : 4;
        for (int byte = 0; byte < 64; ++byte) {
            int active = byte < vl && ((mask >> (byte / width)) & 1);
            int expected = active ? in[byte] : row % 3 == 2 ? 255 :
                row % 3 == 0 && byte < vl ? in[byte + 64] : 0;
            if (out[row][byte] != expected) {
                printf("row %d byte %d: %d expected %d\n", row, byte, out[row][byte], expected);
                return 1;
            }
        }
    }
    puts("PASS");
    return 0;
}
