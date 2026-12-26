#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef unsigned scatter(const void *, const void *, unsigned, void *);
extern scatter ddx, ddy, ddz, dsx, dsy, dsz, dqx, dqy, dqz, dpx, dpy, dpz;
extern scatter qdx, qdy, qdz, qsx, qsy, qsz, qqx, qqy, qqz, qpx, qpy, qpz;

int main(void)
{
    scatter *cases[] = { ddx, ddy, ddz, dsx, dsy, dsz, dqx, dqy, dqz, dpx, dpy, dpz,
                         qdx, qdy, qdz, qsx, qsy, qsz, qqx, qqy, qqz, qpx, qpy, qpz };
    unsigned char data[64], out[96], expected[96];
    for (int i = 0; i < 64; ++i)
        data[i] = 3 * i + 1;
    for (int n = 0; n < 24; ++n) {
        int width = (n / 6) % 2 ? 8 : 4;
        int lanes = (16 << (n % 3)) / (n < 6 ? 4 : 8);
        for (unsigned m = 0; m < 256; ++m) {
            unsigned mask = m | ((m ^ 0xa5) << 8);
            int32_t d[16];
            int64_t q[8];
            memset(out, 0xee, sizeof(out));
            memset(expected, 0xee, sizeof(expected));
            for (int i = 0; i < 16; ++i) {
                int active = i < lanes && (mask & (1 << i));
                d[i] = active ? lanes / 2 - i - 1 : INT32_MAX;
                if (i < 8)
                    q[i] = d[i];
                if (active)
                    memcpy(expected + 40 + (d[i] + 1) * width, data + i * width, width);
            }
            const void *indices = n >= 12 ? (const void *)q : (const void *)d;
            unsigned left = cases[n](data, indices, mask, out + 40);
            if (left || memcmp(out, expected, sizeof(out))) {
                printf("case %d mask %#x: remaining %#x\n", n, mask, left);
                return 1;
            }
        }
    }
    puts("scatter DD, DQ, QD, QQ: PASS");
    return 0;
}
