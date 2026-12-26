#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern void conflict_ops(const void *, void *, unsigned, const void *);

int main(void)
{
    uint64_t in[8] = { 0, 1, 0x100000001, 0, 0x8000000000000000, 0, 1, 0x100000001 };
    const unsigned masks[] = { 0xffff, 0x9164, 0x8080, 0 };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    for (int i = 0; i <= 64; ++i) {
        if (i != 0) {
            in[1] = in[6] = UINT64_C(1) << (i - 1);
            in[2] = in[7] = in[1] - 1;
            in[4] = ~in[1];
        }
        for (int m = 0; m < 4; ++m) {
            uint64_t out[20][8];
            conflict_ops(in, out, masks[m], masks[m] ? in : guard);
            for (int j = 0; j < 20; ++j) {
                printf("%d/%d/%d:", i, m, j);
                for (int k = 0; k < 8; ++k)
                    printf(" %016" PRIx64, out[j][k]);
                putchar('\n');
            }
        }
    }
    return munmap(guard, page);
}
