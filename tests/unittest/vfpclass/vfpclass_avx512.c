#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern void classify(const void *, uint64_t *, unsigned, const void *);

int main(void)
{
    const uint64_t data[] = {
        0, 0x8000000000000000, 1, 0x800fffff807fffff,
        0x7ff0000000000000, 0xfff0000000000000, 0x7ff000017f800001, 0xfff80001ffc12345,
        0x7ff800017fc10002, 0xfff12345ff812345, 0x3ff000003f800000, 0xbff00000bf800000,
        0x4000000080000000, 0xc000000080000000, 0x7fefffff7f800000, 0x00100000ff800000
    };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    unsigned masks[] = { 0xffff, 0x8211, 0x5482, 0 };
    for (int i = 0; i < 16; ++i) {
        uint64_t a[8], out[52];
        for (int k = 0; k < 8; ++k)
            a[k] = data[(i + k) % 16];
        for (int m = 0; m < 4; ++m) {
            for (int daz = 0; daz < 2; ++daz) {
                _mm_setcsr(0x1f84 | (daz << 6));
                classify(a, out, masks[m], guard);
                printf("%d/%d/%d/%x:", i, m, daz, _mm_getcsr());
                for (int k = 0; k < 52; ++k)
                    printf(" %016" PRIx64, out[k]);
                putchar('\n');
            }
        }
    }
    _mm_setcsr(0x1f80);
    return munmap(guard, page);
}
