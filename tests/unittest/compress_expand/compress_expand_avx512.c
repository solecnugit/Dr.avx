#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void compress_expand_func(void *a, void *b, uint64_t k, void *out);
extern void compress_expand_guard(void *p, uint64_t k);
extern void expand_source(void *src, uint64_t k, void *out);

int
main(void)
{
    uint8_t a[64], b[64], out[72][64];
    uint64_t masks[] = { 0, 0x8000, 0xab56, 0xffff };
    for (int i = 0; i < 64; ++i) {
        a[i] = i + 1;
        b[i] = 255 - i;
    }
    for (int m = 0; m < 4; ++m) {
        memset(out, 99, sizeof(out));
        compress_expand_func(a, b, masks[m], out);
        int n = 0;
        for (int vl = 16; vl <= 64; vl *= 2) {
            for (int op = 0; op < 4; ++op) {
                int w = op % 2 ? 8 : 4;
                uint8_t ref[6][64] = { 0 };
                memcpy(ref[0], b, vl);
                memset(ref[1], 99, 64);
                memcpy(ref[3], b, vl);
                int j = 0;
                for (int i = 0; i < vl; i += w) {
                    if ((masks[m] >> (i / w)) & 1) {
                        for (int r = 0; r < 3; ++r) {
                            memcpy(ref[r] + j, a + i, w);
                            memcpy(ref[r+3] + i, a + j, w);
                        }
                        j += w;
                    }
                }
                for (int r = 0; r < 6; ++r, ++n) {
                    if (memcmp(out[n], ref[r], 64)) {
                        printf("mask %lx case %d failed\n", masks[m], n);
                        return 1;
                    }
                }
            }
        }
    }
    for (int m = 0; m < 4; ++m) {
        expand_source(a, masks[m], out);
        for (int n = 0; n < 16; ++n) {
            if (memcmp(out[n], a, 64)) {
                printf("mask %lx expand %d changed its source\n", masks[m], n);
                return 1;
            }
        }
    }
    long page = sysconf(_SC_PAGESIZE);
    char *p = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE) != 0)
        return 1;
    compress_expand_guard(p + page - 4, 0x8000);
    compress_expand_guard(p + page, 0);
    munmap(p, 2 * page);
    puts("PASS");
    return 0;
}
