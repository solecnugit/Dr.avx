#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void narrow(const void *, void *, unsigned);
extern void boundary(const void *, void *);

int main(void)
{
    uint64_t data[] = { 0, 1, 127, 128, 255, 256, 32767, 32768, 65535, 65536,
                        0x7fffffff, 0x80000000, 0xffffffff, 0x100000000,
                        -1, -128, -129, -32768, -32769, -2147483648, -2147483649,
                        INT64_MIN, INT64_MAX, 0xfe7f008180ff55aa };
    unsigned masks[] = { 0, 0xaa87c511, ~0U };
    uint64_t out[18 * 7][8];
    for (int m = 0; m < 3; ++m) {
        for (int i = 0; i < 24; i += 8) {
            memset(out, 0xa5, sizeof(out));
            narrow(data + i, out, masks[m]);
            for (int j = 0; j < 18 * 7; ++j) {
                printf("%d/%d/%d:", m, i, j);
                for (int k = 0; k < 8; ++k)
                    printf(" %016" PRIx64, out[j][k]);
                putchar('\n');
            }
        }
    }
    long page = sysconf(_SC_PAGESIZE);
    unsigned char *p = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE,
                            MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE))
        return 1;
    boundary(data + 16, p + page);
    printf("edge: %02x %02x\n", p[page - 2], p[page - 1]);
    return munmap(p, 2 * page);
}
