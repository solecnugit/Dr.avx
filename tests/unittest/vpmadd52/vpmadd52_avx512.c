#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern void madd52(const void *, void *, unsigned, const void *);

int main(void)
{
    uint64_t data[] = {
        0, UINT64_MAX, 0x03ffffff, 0x04000000, 0xfffffffffffff, 0x10000000000000,
        0xfedcba9876543210, 0x0123456789abcdef, UINT64_MAX, 0xfffffffffffff,
        0x04000001, 0x03ffffff, 0xfffffffffffff, 0xffff000000000001, 1, 0x89abcdef01234567
    };
    const unsigned masks[] = { 0xff, 0x81, 0x5a, 0 };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    for (int i = 0; i < 64; ++i) {
        for (int m = 0; m < 4; ++m) {
            uint64_t out[12][8];
            madd52(data, out, masks[m], masks[m] ? data + 8 : guard);
            for (int j = 0; j < 12; ++j) {
                printf("%d/%d/%d:", i, m, j);
                for (int k = 0; k < 8; ++k)
                    printf(" %016" PRIx64, out[j][k]);
                putchar('\n');
            }
        }
        for (int j = 0; j < 16; ++j)
            data[j] = data[j] * UINT64_C(6364136223846793005) + j + 1;
    }
    return munmap(guard, page);
}
