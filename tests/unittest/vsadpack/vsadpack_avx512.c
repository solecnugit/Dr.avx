#include <inttypes.h>
#include <stdio.h>

extern uint64_t *sad_ops(const void *, uint64_t *, uint64_t);
extern uint64_t *pack_ops(const void *, uint64_t *, uint64_t);

int main(void)
{
    const uint64_t data[] = {
        0x0011223344556677, 0x0123456789abcdef, 0x800000007fffffff, 0x80817fff8000007f,
        0x0000ffff00010000, 0x00008000ffff7fff, 0x007f008000ff0100, 0xff80ff7f8000ffff,
        0x00817f571d23fc02, 0xff00fe01fd0203fc, 0x00007fffffff8000, 0x80ff00ff7f8080ff,
        0x000100010000ffff, 0x7fff8000ffff0001, 0x0000000000000000, 0xffffffffffffffff
    };
    const uint64_t masks[] = { 0x95214c7b60134389, UINT64_MAX, 0 };
    uint64_t out[64 * 8];
    for (int i = 0; i < 3; ++i) {
        uint64_t *end = sad_ops(data, out, masks[i]);
        end = pack_ops(data, end, masks[i]);
        for (int j = 0; out + j * 8 < end; ++j) {
            printf("%d/%d:", i, j);
            for (int k = 0; k < 8; ++k)
                printf(" %016" PRIx64, out[j * 8 + k]);
            putchar('\n');
        }
    }
    return 0;
}
