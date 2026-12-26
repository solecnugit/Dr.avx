#include <inttypes.h>
#include <stdio.h>

extern void mixed(const void *, void *);

int main(void)
{
    uint32_t input[32 * 16];
    static uint64_t output[256][32 * 8 + 1];
    for (unsigned i = 0; i < 32 * 16; ++i)
        input[i] = 0x3f000000u + i * 10007;
    mixed(input, output);
    for (int i = 0; i < 256; ++i) {
        /* The sequence starts with INT32_MAX + 1. Check the arithmetic flags
         * and the rest of RAX even when the runner compares only exit codes. */
        if (output[i][32 * 8] != 0x80009601u) {
            printf("FAIL: sequence %d changed RAX or flags\n", i);
            return 1;
        }
        /* One line per sequence for the native/rewritten stdout comparison. */
        for (int j = 0; j < 32 * 8; ++j)
            printf("%016" PRIx64, output[i][j]);
        putchar('\n');
    }
    return 0;
}
