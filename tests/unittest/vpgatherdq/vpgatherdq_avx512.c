#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef unsigned gather(const void *, const void *, unsigned, void *);
extern gather dq2, dq4, dq8, dp2, dp4, dp8, qq2, qq4, qq8, qp2, qp4, qp8;
extern gather dd2, dd4, dd8, ps2, ps4, ps8;

int main(void)
{
    gather *cases[] = { dq2, dq4, dq8, dp2, dp4, dp8, qq2, qq4, qq8, qp2, qp4, qp8,
                        dd2, dd4, dd8, ps2, ps4, ps8 };
    unsigned char data[64], out[64], expected[64];
    for (int i = 0; i < 64; ++i)
        data[i] = 3 * i + 1;
    for (int n = 0; n < 18; ++n) {
        int width = n < 12 ? 8 : 4;
        int lanes = (16 << (n % 3)) / width;
        for (unsigned m = 0; m < 256; ++m) {
            unsigned mask = m | ((m ^ 0xa5) << 8);
            int32_t d[16];
            int64_t q[8];
            memset(out, 0xee, sizeof(out));
            memset(expected, 0, sizeof(expected));
            for (int i = 0; i < 64 / width; ++i) {
                int active = mask & (1 << i);
                d[i] = active ? 32 / width - 1 - i : INT32_MAX;
                if (i < 8)
                    q[i] = d[i];
                if (i < lanes)
                    memcpy(expected + i * width, active ? data + 64 - (i+1)*width : out, width);
            }
            const void *indices = n >= 6 && n < 12 ? (const void *)q : (const void *)d;
            unsigned left = cases[n](data + 32 - width, indices, mask, out);
            if (left || memcmp(out, expected, sizeof(out))) {
                printf("case %d, mask %#x: left %#x, data %s\n", n, mask, left,
                       memcmp(out, expected, sizeof(out)) ? "wrong" : "ok");
                return 1;
            }
        }
    }
    puts("gather DD, DQ, QQ: PASS");
    return 0;
}
