#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern uint64_t *vbmi2(const void *data, void *out, uint64_t mask, const void *mem, void *store,
                       const void *valid);
extern uint64_t *edge(const void *data, void *out, uint64_t unused, void *mem);

static void
dump(const char *tag, int i, int m, const uint64_t *from, const uint64_t *to)
{
    for (int j = 0; from + 8 * j < to; ++j) {
        printf("%s%d/%d/%d:", tag, i, m, j);
        for (int k = 0; k < 8; ++k)
            printf(" %016" PRIx64, from[8 * j + k]);
        putchar('\n');
    }
}

int main(void)
{
    /* 64 qwords: the initial destination, three register sources, and four
     * vectors of memory operands. Counts and shift amounts come from the
     * same data, so they include values at and above the lane width. */
    uint64_t data[64];
    for (int j = 0; j < 64; ++j)
        data[j] = 0x0123456789abcdefull * (j + 1) ^ (0xf0e1d2c3b4a59687ull >> (j % 61));
    data[8] = 0;
    data[9] = ~0ull;
    data[33] = 0x8000000080008080ull;
    const uint64_t masks[] = { ~0ull, 0x8181818181818181ull, 0x5aa5f00f0ff0a55aull, 0 };
    long page = sysconf(_SC_PAGESIZE);
    char *pages = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (pages == MAP_FAILED || mprotect(pages + page, page, PROT_NONE) != 0)
        return 1;
    char *guard = pages + page;
    static uint64_t out[160][8];
    uint64_t store[64];
    for (int i = 0; i < 24; ++i) {
        for (int m = 0; m < 4; ++m) {
            memset(store, 0xa5, sizeof(store));
            const void *mem = masks[m] ? (const void *)(data + 32) : guard;
            void *dst = masks[m] ? (void *)store : guard;
            uint64_t *end = vbmi2(data, out, masks[m], mem, dst, data + 32);
            dump("", i, m, out[0], end);
            if (masks[m])
                dump("st", i, m, store, store + 64);
        }
        memcpy(guard - 32, data + 40, 32);
        uint64_t *end = edge(data, out, 0, guard - 32);
        dump("edge", i, 0, out[0], end);
        dump("edgest", i, 0, (uint64_t *)(guard - 64), (uint64_t *)guard);
        for (int j = 0; j < 64; ++j)
            data[j] = data[j] * 6364136223846793005ull + 1442695040888963407ull + j;
    }
    return 0;
}
