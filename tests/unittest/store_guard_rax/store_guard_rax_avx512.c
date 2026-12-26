/* Masked stores that address memory through RAX and cross into an unmapped
 * page with inactive elements only. The rewriter's page test must not leave
 * RAX changed when it computes element addresses. */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

typedef void (*store_t)(const void *src, uint64_t mask, void *dst);
#define DECLARE(name) extern void name##_base(const void *, uint64_t, void *); \
    extern void name##_index(const void *, uint64_t, void *);
DECLARE(compressw) DECLARE(compressd) DECLARE(storeb) DECLARE(storew) DECLARE(movwb) DECLARE(movdw)

int main(int argc, char **argv)
{
    /* Page 0 is written; page 1 is unmapped, as hardware sees it. A wrong
     * RAX-based address lands near address 0; a wrong RAX-indexed one in
     * the read-only pages 2 and 3, where writing back a byte faults. */
    unsigned char *page = mmap(NULL, 5 * 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED)
        return 1;
    memset(page + 2 * 4096, 0x5a, 2 * 4096);
    if (mprotect(page + 4096, 4096, PROT_NONE) != 0 || mprotect(page + 2 * 4096, 2 * 4096, PROT_READ) != 0 ||
        mprotect(page + 4 * 4096, 4096, PROT_NONE) != 0)
        return 1;
    unsigned char *end = page + 4096;
    unsigned char src[64];
    for (int i = 0; i < 64; ++i)
        src[i] = (unsigned char)(0x41 + 3 * i);
    /* width: bytes per stored element; lanes: elements in the operand;
     * packed: active elements are stored contiguously. */
    static const struct { const char *name; store_t f; int width, lanes, packed; } cases[] = {
#define CASE(name, width, lanes, packed) { #name "_base", name##_base, width, lanes, packed }, \
        { #name "_index", name##_index, width, lanes, packed },
        CASE(compressw, 2, 32, 1) CASE(compressd, 4, 16, 1) CASE(storeb, 1, 64, 0)
        CASE(storew, 2, 32, 0) CASE(movwb, 1, 32, 0) CASE(movdw, 2, 16, 0)
    };
    for (unsigned c = 0; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        /* An optional argument runs one case. */
        if (argc > 1 && strcmp(argv[1], cases[c].name) != 0)
            continue;
        int lanes = cases[c].lanes;
        for (int n = 1; n < lanes; n += 3) {
            /* n active elements end exactly at the page end. */
            uint64_t low = (1ull << n) - 1;
            uint64_t mask = cases[c].packed ? low << (lanes - n) : low;
            memset(end - 128, 0xee, 128);
            cases[c].f(src, mask, end - n * cases[c].width);
            printf("%s n=%2d:", cases[c].name, n);
            for (int i = 0; i < 128; ++i)
                printf("%02x", end[i - 128]);
            putchar('\n');
        }
    }
    return 0;
}
