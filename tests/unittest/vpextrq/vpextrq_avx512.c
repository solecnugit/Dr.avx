#include <inttypes.h>
#include <stdio.h>

extern void extract(const uint64_t *, uint64_t *);
extern void narrow(const uint64_t *, uint64_t *);

int main(void)
{
    uint64_t data[] = { 9, 7, 5, 3, 3, 4, 5, 6, 0x123456789abcdef0, 0x13579bdf2468ace0,
                        0xeeeeddddccccbbbb, 0x8877665544332211 };
    uint64_t out[32] = { 0 };
    extract(data, out);
    for (int i = 0; i < 4; ++i) {
        if (out[8 * i] != data[i] * data[i + 4] || out[i + 4] != data[i + 8]) {
            printf("lane %d: product=%" PRIu64 " live ymm10=%016" PRIx64 "\n", i, out[8*i], out[i+4]);
            return 1;
        }
    }
    narrow(data + 8, out);
    for (int i = 0; i < 32; ++i)
        printf("%016" PRIx64 "\n", out[i]);
    return 0;
}
