#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern int widen(const void *, void *, unsigned, const void *);

int main(void)
{
    const uint64_t data[] = { 0x80007fff0180fffe, 0xffff000000ffaaaa,
                              0x7fffffff80000000, 0xffffffff00000000,
                              0x1111222233334444, 0xaaaa5555ffff0000,
                              0x7766554433221100, 0x8899aabbccddeeff };
    unsigned masks[] = { 0, 0xa573d24d, ~0U };
    long page = sysconf(_SC_PAGESIZE);
    unsigned char *p = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE,
                            MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE))
        return 1;
    memcpy(p + page - 32, data, 32);
    for (int m = 0; m < 3; ++m) {
        uint64_t out[6 * 13][8];
        if (widen(data, out, masks[m], p + page)) {
            puts("flags clobbered");
            return 1;
        }
        for (int j = 0; j < 6 * 13; ++j) {
            printf("%d/%d:", m, j);
            for (int k = 0; k < 8; ++k)
                printf(" %016" PRIx64, out[j][k]);
            putchar('\n');
        }
    }
    return munmap(p, 2 * page);
}
