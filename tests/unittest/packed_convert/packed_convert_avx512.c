#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern void packed(const void *, void *, unsigned, const void *);

int main(void)
{
    const uint64_t data[][8] = {
        { 0x8000000000000000, 0xffffffff7fffffff, 0x7f80000100000001, 0x3fc00000bf000001,
          0xcf0000004f000000, 0x0100000101000003, 0xff7fffff7f7fffff, 0x8080000100810001 },
        { 1, 0x7ff0000000000001, 0xbfe0000000000000, 0x41dfffffffe00000,
          0x41e0000000100000, 0xc1e0000000100000, 0x3ff0000010000000, 0x7fefffffffffffff },
        { 0x43dfffffffffffff, 0x43e0000000000000, 0x43efffffffffffff, 0x43f0000000000000,
          0x41effffffff00000, 0x41efffffffffffff, 0x41f0000000000000, 0xc3e0000000000000 },
        { 0x5f0000005effffff, 0x5f8000005f7fffff, 0x4f7fffff4f800000, 0xbf000000df000000,
          0x8000000000000401, 0x8000008000000001, 0xffffffffffffffff, 0x7fffffffffffffff }
    };
    int page = sysconf(_SC_PAGESIZE);
    char *mem = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED)
        return 1;
    const unsigned masks[] = { 0, 0xffff, 0x5239, 0xfffc, 0x8000 };
    uint32_t out[27][6 * 16 + 1]; /* Six ZMM results and MXCSR per group. */
    for (int d = 0; d < 4; ++d) {
        for (int m = 0; m < 5; ++m) {
            for (int r = 0; r < 4; ++r) {
                _mm_setcsr(0x1f80 | (r << 13));
                packed(data[d], out, masks[m], mem);
                for (int j = 0; j < 27; ++j) {
                    printf("%d/%d/%d/%d:", d, m, r, j);
                    for (int k = 0; k < 6 * 16 + 1; ++k)
                        printf(" %08x", out[j][k]);
                    putchar('\n');
                }
            }
        }
    }
    _mm_setcsr(0x1f80);
    return munmap(mem, page);
}
