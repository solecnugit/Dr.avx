/* Build with make. */
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void vpcmp_func(void *a, void *b, uint64_t mask, uint64_t *out);
extern uint64_t vpcmp_guard(void *p, uint64_t mask);

static uint64_t
element(uint8_t *p, int width)
{
    uint64_t value = 0;
    memcpy(&value, p, width);
    return value;
}

int
main(void)
{
    uint8_t a[64], b[64];
    uint64_t mask = 0x89abcdefefcdab89;
    for (int i = 0; i < 64; i++) {
        a[i] = 131 * i + 19;
        b[i] = (i % 19 < 9) ? a[i] : 73 * i;
    }
    uint64_t out[339], ref[339] = { 0 };
    vpcmp_func(a, b, mask, out);
    int n = 0;
    for (int vl = 16; vl <= 64; vl *= 2) {
        for (int w = 1; w <= 8; w *= 2) {
            for (int i = 0; i < vl / w; i++) {
                uint64_t x = element(a + i * w, w), y = element(b + i * w, w);
                int64_t sx = (int64_t)(x << (64 - 8 * w)) >> (64 - 8 * w);
                int64_t sy = (int64_t)(y << (64 - 8 * w)) >> (64 - 8 * w);
                uint64_t bit = 1ULL << i;
                int predicates[] = { sx == sy, x == y, sx < sy, x < y, sx <= sy, x <= y, 0, 0,
                                     sx != sy, x != y, sx >= sy, x >= y, sx > sy, x > y, 1, 1,
                                     x == y, sy > sx, (x & y) != 0, (x & y) == 0 };
                /* Per predicate: signed, unsigned {k}, signed {k}; then four tests. */
                for (int k = 0; k < 20; k++) {
                    int masked = (k < 16 && (k & 1)) || k == 16 || k == 19;
                    int slot = k < 16 ? k / 2 * 3 + (k & 1) : k + 8;
                    if (predicates[k] && (!masked || (mask & bit)))
                        ref[n + slot] |= bit;
                    if (k < 16 && !(k & 1) && predicates[k] && (mask & bit))
                        ref[n + slot + 2] |= bit;
                }
            }
            n += 28;
        }
    }
    for (int i = 0; i < 8; i++) {
        ref[n] |= (element(a + i * 4, 4) > 1) << i;
        ref[n + 1] |= ((element(a + i * 8, 8) < element(b, 8)) << i) & mask;
    }
    ref[n + 2] = 0x03ff;
    for (int i = 0; i < n + 3; ++i) {
        if (ref[i] != out[i]) {
            printf("compare %d: %lx expected %lx\n", i, out[i], ref[i]);
            return 1;
        }
    }
    long page = sysconf(_SC_PAGESIZE);
    char *p = mmap(NULL, 2 * page, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE) != 0 ||
        vpcmp_guard(p + page - 3, 5) != 5 || vpcmp_guard(p + page, 0) != 0)
        return 1;
    munmap(p, 2 * page);
    puts("PASS");
    return 0;
}
