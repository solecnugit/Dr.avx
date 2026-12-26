/* Build with make. loop.py compares all result bits and MXCSR against native. */
#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>

extern int from_int(uint64_t, const uint64_t *, uint64_t *);
extern int to_int(const uint64_t *, uint64_t *);
extern void to_unsigned(const uint64_t *, uint64_t *);
extern void to_signed(const uint64_t *, uint64_t *);
extern void from_signed(uint64_t, const uint64_t *, uint64_t *);
extern uint64_t alias_conversions(uint32_t, double *);
extern double unpack_sum(const uint16_t *, unsigned);

static void dump(const uint64_t *out, int count)
{
    printf("mxcsr=%x", _mm_getcsr());
    for (int i = 0; i < count; ++i)
        printf(" %016" PRIx64, out[i]);
    puts("");
}

int main(void)
{
    const uint64_t cases[] = {
        0, 1, 0x80000001, 0xffffffff, 0x7fffffffffffffff, 0x8000000000000000,
        0x8000000000000401, 0xc000008000000001, UINT64_MAX,
        0xbfe00000bf000000, 0xbff80000bfc00000, 0x41e000004f000000,
        0x41f000004f800000, 0x43e000005f000000, 0x43efffff5f7fffff,
        0x43f000005f800000, 0x7ff000007f800000, 0x7ff800007fc00000,
        0x41dffffffff00000, 0x41effffffff80000, 0xbfe0000000000000,
        0xbfe80000bf400000, 0x8000000080000001, 0x3ff800003fc00000,
    };
    uint64_t src[8] = { 0, 0x123456789abcdef0, 3, 4, 5, 6, 7, 8 };
    uint64_t out[64];
    const uint16_t words[] = { 0, 1, 32767, 32768, 65535 };
    double sum = unpack_sum(words, sizeof(words) / sizeof(words[0]));
    if (sum != 131071.0) {
        printf("perlbench unpack sum via edx: %.0f\n", sum);
        return 1;
    }
    double intermediate;
    uint64_t result = alias_conversions(12345, &intermediate);
    if (intermediate != 12345.0 || result != 12345) {
        printf("eax -> xmm0 -> r12: %.0f -> %" PRIu64 "\n", intermediate, result);
        return 1;
    }
    for (unsigned mode = 0; mode < 4; ++mode) {
        unsigned csr = 0x1f80 | (mode << 13);
        for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            src[0] = cases[i];
            _mm_setcsr(csr);
            if (from_int(src[0], src, out)) {
                puts("integer to float clobbered flags or the red zone");
                return 1;
            }
            dump(out, 64);
            _mm_setcsr(csr);
            if (to_int(src, out)) {
                puts("float to integer clobbered flags or the red zone");
                return 1;
            }
            dump(out, 5);
            _mm_setcsr(csr);
            to_unsigned(src, out);
            dump(out, 10);
            _mm_setcsr(csr);
            from_signed(src[0], src, out);
            dump(out, 24);
            _mm_setcsr(csr | 0x20);
            to_signed(src, out);
            dump(out, 6);
        }
    }
    _mm_setcsr(0x1f80);
    return 0;
}
