#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void masked_move_func(void *a, void *b, uint64_t k, void *out);
extern void masked_move_guard(void *p, uint64_t k);

int
main(void)
{
    uint8_t a[64] __attribute__((aligned(64))), b[64] __attribute__((aligned(64)));
    uint8_t out[126][64] __attribute__((aligned(64)));
    uint64_t k = 0xa57912348765bcda;
    int widths[] = { 8, 4, 8, 4, 2, 1, 4, 8, 4, 8, 1, 2, 4, 8, 4, 8 };
    for (int i = 0; i < 64; ++i) {
        a[i] = i + 1;
        b[i] = 255 - i;
    }
    memset(out, 99, sizeof(out));
    masked_move_func(a, b, k, out);
    int n = 0;
    for (int vl = 64; vl >= 16; vl /= 2) {
        for (int op = 0; op < 16; ++op) {
            for (int mode = 0; mode < (op < 10 ? 3 : 2); ++mode, ++n) {
                for (int i = 0; i < 64; ++i) {
                    int active = i < vl && ((k >> (i / widths[op])) & 1);
                    int ref = active ? b[i] : mode == 2 ? 99 : mode == 0 && i < vl ? a[i] : 0;
                    if (out[n][i] != ref) {
                        printf("case %d byte %d: %d expected %d\n", n, i, out[n][i], ref);
                        return 1;
                    }
                }
            }
        }
    }
    long page = sysconf(_SC_PAGESIZE);
    char *p = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE) != 0)
        return 1;
    masked_move_guard(p + page - 8, 1);
    masked_move_guard(p + page, 0);
    munmap(p, 2 * page);
    puts("PASS");
    return 0;
}
