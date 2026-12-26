#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern uint64_t *shifts(const void *, uint64_t *, uint64_t, const void *);

int main(void)
{
    const uint64_t counts[] = { 0, 1, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65, 255, UINT64_MAX,
        0x8000000000000001, 0x000f00100001001f, 0xfffe000700000002, 0x0011000300040000 };
    const uint64_t masks[] = { 0xffffffff, 0x581342ae, 1, 0, 0x8000ff00 };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    uint64_t data[16], out[192 * 8];
    for (int i = 0; i < 18; ++i) {
        for (int j = 0; j < 8; ++j) {
            data[j] = UINT64_C(0x81410480f6283b59) * (i + j + 1);
            data[8 + j] = counts[(i + j) % 18];
        }
        for (int m = 0; m < 5; ++m) {
            uint64_t *end = shifts(data, out, masks[m], masks[m] ? data + 8 : guard);
            if (end == NULL)
                return 1;
            for (int n = 0; out + n * 8 < end; ++n) {
                printf("%d/%d/%d:", i, m, n);
                for (int j = 0; j < 8; ++j)
                    printf(" %016" PRIx64, out[n * 8 + j]);
                putchar('\n');
            }
        }
    }
    return munmap(guard, page);
}
