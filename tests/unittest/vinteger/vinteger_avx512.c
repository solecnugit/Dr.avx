#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern uint64_t *integer_ops(const void *, uint64_t *, uint64_t, const void *);

int main(void)
{
    const uint64_t data[] = {
        0, 1, UINT64_MAX, 0x8000000000000000, 0x7fffffffffffffff, 0x807f800080000001,
        0xff00010080007fff, 0x7123456789abcdef, 0xffffffff00000001, 0x8000000000000001,
        0x7fff7fff80008000, 0x8000800080008000, 0x7fffffff80000000, 0x80807fff7fff8000,
        0x0123456789abcdef, 0xfedcba9876543210
    };
    const uint64_t masks[] = { 0xffc0, UINT64_MAX, 0x81742fea5b013648, 1, 0 };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    uint64_t out[256 * 8];
    for (int i = 0; i < 5; ++i) {
        uint64_t *end = integer_ops(data, out, masks[i], masks[i] ? data + 8 : guard);
        if (!end)
            return 1;
        for (int j = 0; out + j * 8 < end; ++j) {
            printf("%d/%d:", i, j);
            for (int k = 0; k < 8; ++k)
                printf(" %016" PRIx64, out[j * 8 + k]);
            putchar('\n');
        }
    }
    return munmap(guard, page);
}
