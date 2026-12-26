#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <xmmintrin.h>

extern void vcmp_func(void *a, void *b, uint64_t k, void *out);
extern uint64_t vcmp_guard(void *p, void *b);

int
main(void)
{
    float a[16] = { -0., -1., 2., NAN, -INFINITY, INFINITY, NAN, 0., 1., -2., 0., NAN };
    double b[8] = { NAN, -1., 2., 0., 1., NAN, INFINITY, -INFINITY };
    uint64_t out[32][5], k = 0xabcd;
    unsigned csr = _mm_getcsr();
    _mm_setcsr(csr & ~0x3f);
    if (vcmp_guard(NULL, b) != 0 || (_mm_getcsr() & 0x3f) != 0)
        return 1;
    vcmp_func(a, b, k, out);
    _mm_setcsr(csr);
    /* Predicate truth bits for less, equal, greater and unordered. */
    int table[] = { 2, 1, 3, 8, 13, 14, 12, 7, 10, 9, 11, 0, 5, 6, 4, 15 };
    for (int i = 0; i < 32; ++i) {
        int pred = table[i % 16];
        uint64_t ps = 0, pd = 0;
        for (int j = 0; j < 16; ++j) {
            int relation = isnan(a[j]) ? 8 : a[j] < 0 ? 1 : a[j] == 0 ? 2 : 4;
            if (pred & relation)
                ps |= 1u << j;
            if (j < 8 && (pred & (isnan(b[j]) ? 8 : 2)))
                pd |= 1u << j;
        }
        uint64_t ref[] = { ps & k, pd & 15, ps & 1, pd & 1, pd };
        for (int j = 0; j < 5; ++j) {
            if (out[i][j] != ref[j]) {
                printf("predicate %d case %d: %lx expected %lx\n", i, j, out[i][j], ref[j]);
                return 1;
            }
        }
    }
    puts("PASS");
    return 0;
}
