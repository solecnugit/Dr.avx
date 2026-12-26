#include <inttypes.h>
#include <stdio.h>

extern void add(const uint64_t *, uint64_t *, const uint64_t *, unsigned);

int main(void)
{
    uint64_t data[24], out[48];
    for (int i = 0; i < 24; ++i)
        data[i] = UINT64_MAX - UINT64_C(0x100000001) * (i + 3);
    for (unsigned mask = 0; mask <= 255; ++mask) {
        add(data, out, mask ? data + 16 : NULL, mask | 0xff00);
        if (out[0] != data[0] + data[2] || out[1] != data[1] + data[3])
            return 1;
        for (int i = 0; i < 48; ++i)
            printf("%016" PRIx64 "\n", out[i]);
    }
    return 0;
}
