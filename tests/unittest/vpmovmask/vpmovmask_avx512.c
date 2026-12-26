#include <stdint.h>
#include <stdio.h>

struct result {
    uint64_t signs[2];
    uint8_t expanded[2][64];
};

extern int vpmovmask_func(const uint8_t *input, uint64_t mask, struct result *out);

int
main(void)
{
    uint8_t input[128];
    struct result out[12];
    for (int pass = 0; pass < 64; ++pass) {
        uint64_t mask = UINT64_C(1) << pass;
        for (int i = 0; i < 128; ++i)
            input[i] = i * 73 + pass * 37 + i / 7;
        if (vpmovmask_func(input, mask, out)) {
            puts("carry or RAX changed");
            return 1;
        }
        int row = 0;
        for (int vl = 16; vl <= 64; vl *= 2) {
            for (int width = 1; width <= 8; width *= 2, ++row) {
                for (int high = 0; high <= 1; ++high) {
                    uint64_t signs = 0;
                    for (int i = 0; i < vl / width; ++i) {
                        int msb = 64 * high + (i + 1) * width - 1;
                        signs |= (uint64_t)(input[msb] >> 7) << i;
                    }
                    if (out[row].signs[high] != signs) {
                        printf("pass %d VL %d width %d high %d: wrong signs\n", pass, vl, width, high);
                        return 1;
                    }
                    for (int i = 0; i < 64; ++i) {
                        int active = high ? i / width != pass : i / width == pass;
                        int expected = i < vl && active ? 255 : 0;
                        if (out[row].expanded[high][i] != expected) {
                            printf("pass %d VL %d width %d high %d: wrong byte %d\n",
                                   pass, vl, width, high, i);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    puts("PASS");
    return 0;
}
