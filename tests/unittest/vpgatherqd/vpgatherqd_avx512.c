/* Build with make. Each inactive address is deliberately unmapped. */
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

typedef unsigned gather(const int *, const int64_t *, unsigned, int *);
extern gather gather2, gather4, gather8;
extern gather gather2ps, gather4ps, gather8ps;

int main(void)
{
    gather *cases[] = { gather2, gather4, gather8, gather2ps, gather4ps, gather8ps };
    const int data[] = { 11, 22, 33, 44, 55, 66, 77, 88 };
    for (int n = 0; n < 6; ++n) {
        int lanes = 2 << (n % 3);
        for (unsigned mask = 0; mask < 256; ++mask) {
            int64_t index[8];
            int out[16];
            for (int i = 0; i < 8; ++i)
                index[i] = mask & (1u << i) ? 3 - i : INT64_C(1) << 35;
            for (int i = 0; i < 16; ++i)
                out[i] = 100 + i;
            unsigned left = cases[n](data + 3, index, mask | 0xff00, out);
            if (left != 0) {
                printf("%d lanes: mask %#x left %#x\n", lanes, mask, left);
                return 1;
            }
            for (int i = 0; i < 16; ++i) {
                int expected = i >= lanes ? 0 : (mask & (1u << i)) ? data[7 - i] : 100 + i;
                if (out[i] != expected) {
                    printf("%d lanes: mask %#x lane %d got %d, expected %d\n",
                           lanes, mask, i, out[i], expected);
                    return 1;
                }
            }
        }
    }
    puts("vpgatherqd: PASS");
    return 0;
}
