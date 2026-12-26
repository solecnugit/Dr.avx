/* Build with make. Compare every byte with native, including cleared lanes. */
#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

extern void int_moves(const uint64_t *, uint64_t *);
extern void half_moves(const uint64_t *, uint64_t *);
typedef void move(const uint64_t *, uint64_t *, uint64_t *, unsigned);
extern move float_moves, double_moves;

int main(void)
{
    uint64_t data[24], out[53];
    for (int i = 0; i < 24; ++i)
        data[i] = UINT64_C(0x1122334455667788) + UINT64_C(0x100000001) * i;
    memset(out, 0, sizeof(out));
    int_moves(data, out);
    if (out[2] != data[0] || out[8] != data[0] || out[16] != (uint32_t)data[0]) {
        puts("vmovq or vmovd lost its scalar");
        return 1;
    }
    for (int i = 0; i < 24; ++i)
        printf("%016" PRIx64 "\n", out[i]);
    move *cases[] = { float_moves, double_moves };
    for (int i = 0; i < 2; ++i) {
        for (unsigned m = 0; m < 2; ++m) {
            uint64_t word = UINT64_C(0x789abcdef0123456);
            memset(out, 0xa5, sizeof(out));
            /* Only bit 0 controls a scalar move. An inactive load or store
             * must not access even a single byte of the null page. */
            cases[i](data, out, m ? &word : NULL, 0xfffe | m);
            printf("memory=%016" PRIx64 "\n", word);
            for (int j = 0; j < 33; ++j)
                printf("%016" PRIx64 "\n", out[j]);
        }
    }
    memset(out, 0xa5, sizeof(out));
    half_moves(data, out);
    for (int i = 0; i < 53; ++i)
        printf("%016" PRIx64 "\n", out[i]);
    return 0;
}
