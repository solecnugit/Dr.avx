/* Every EVEX form of BITALG, GFNI, VAES and VPCLMULQDQ, compared against native. */
#include <inttypes.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

#define ROWS 68

extern void icl_ext(const void *data, void *out, uint64_t mask, const void *mem);

int main(void)
{
    uint64_t data[48];
    for (int j = 0; j < 48; ++j)
        data[j] = 0x0123456789abcdefull * (j + 1) ^ (0xf0e1d2c3b4a59687ull >> (j % 7));
    data[3] = 0;
    data[9] = ~0ull;
    data[17] = 0x8080808080808080ull;
    /* Masks select bytes, words or qword groups, depending on the instruction. */
    const uint64_t masks[] = { ~0ull, 0x8181818181818181ull, 0x5aa5a55a00ff0ff0ull, 0 };
    long page = sysconf(_SC_PAGESIZE);
    void *guard = mmap(NULL, page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guard == MAP_FAILED)
        return 1;
    for (int i = 0; i < 16; ++i) {
        for (int m = 0; m < 4; ++m) {
            uint64_t out[ROWS][8];
            /* A masked memory operand under an all-zero mask must not be read. */
            icl_ext(data, out, masks[m], masks[m] ? data + 24 : guard);
            for (int j = 0; j < ROWS; ++j) {
                printf("%d/%d/%d:", i, m, j);
                for (int k = 0; k < 8; ++k)
                    printf(" %016" PRIx64, out[j][k]);
                putchar('\n');
            }
        }
        for (int j = 0; j < 48; ++j)
            data[j] = data[j] * 6364136223846793005ull + 1442695040888963407ull + j;
    }
    return munmap(guard, page);
}
