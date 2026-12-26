#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern void dot_pop(const void *, void *, unsigned, const void *);

int main(void)
{
    /* Two products of -32768 by -32768 total +2^31 before accumulation. */
    uint32_t data[] = {
        0, 1, 0xffffffff, 0x80000000, 0x7fffffff, 0x80000000, 0x7ffffff0, 0x80000010,
        0x100, 0x80000001, 0x7ffffff0, 0, 0x7fffffff, 0xffffffff, 0x12345678, 0,
        0x80008000, 0x80008000, 0x80008000, 0x80008000, 0xffffffff, 0xffffffff, 0x7fff7fff, 0x7fff7fff,
        0x80000000, 0x80008000, 0x7fff7fff, 0, 0x55555555, 0xaaaaaaaa, 0xffffffff, 0xffffffff,
        0x80008000, 0x80008000, 0x80008000, 0x80008000, 0x7f7f7f7f, 0x80808080, 0x7fff7fff, 0x80008000,
        0x80000000, 0x7fff7fff, 0x80008000, 0xffffffff, 0, 0x01020304, 0x7f7f7f7f, 0x80808080
    };
    const unsigned masks[] = { 0xffff, 0x8181, 0x5aa5, 0 };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    for (int i = 0; i < 32; ++i) {
        for (int m = 0; m < 4; ++m) {
            uint64_t out[30][8];
            dot_pop(data, out, masks[m], masks[m] ? data + 32 : guard);
            for (int j = 0; j < 30; ++j) {
                printf("%d/%d/%d:", i, m, j);
                for (int k = 0; k < 8; ++k)
                    printf(" %016" PRIx64, out[j][k]);
                putchar('\n');
            }
        }
        for (int j = 0; j < 48; ++j)
            data[j] = data[j] * 1664525u + 1013904223u + j;
    }
    return munmap(guard, page);
}
