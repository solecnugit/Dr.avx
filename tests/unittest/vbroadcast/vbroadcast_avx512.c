#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void broadcast(const uint64_t *, uint64_t *, const uint64_t *, unsigned);
extern void tuples(const uint64_t *, uint64_t *, const void *, uint64_t);

int main(void)
{
    uint64_t data[8], out[144];
    unsigned masks[] = { 0, 1, 2, 8, 0x80, 0x100, 0x8000, 0x5a3c, 0xffff };
    for (int i = 0; i < 8; ++i)
        data[i] = UINT64_C(0x13579bdf01234567) + i * UINT64_C(0x100000001);
    for (unsigned i = 0; i < sizeof(masks) / sizeof(masks[0]); ++i) {
        broadcast(data, out, masks[i] ? data + 1 : NULL, masks[i]);
        for (int j = 0; j < 80; ++j)
            printf("%016" PRIx64 "\n", out[j]);
    }
    int page = sysconf(_SC_PAGESIZE);
    char *p = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE))
        return 1;
    memcpy(p + page - 8, data, 8);
    const uint64_t cases[] = { 0, 1, 0x100, 0x8000000000000000, 0x9876abcdef13571a, UINT64_MAX };
    for (int i = 0; i < 6; ++i) {
        tuples(data, out, i < 4 ? p + page - (i == 0 ? 0 : 8) : (char *)data, cases[i]);
        for (int j = 0; j < 144; ++j)
            printf("%016" PRIx64 "\n", out[j]);
    }
    munmap(p, 2 * page);
    return 0;
}
