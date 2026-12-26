#include <stdint.h>
#include <stdio.h>

extern void insert_scalar(const void *, void *);

int main(void)
{
    unsigned char in[80], out[336] = { 0 };
    for (int i = 0; i < 80; ++i)
        in[i] = i + 129;
    insert_scalar(in, out);
    for (int i = 0; i < 336; ++i)
        printf("%02x", out[i]);
    puts("");
    return out[8] != in[28] || out[64 + 4] != in[12] || out[128 + 13] != in[32] ||
           out[128 + 8] != in[18] || out[192 + 7] != in[39] || out[256] != in[12] ||
           out[260] != 0 || out[264] != in[28] || out[303] != in[31];
}
