#include <immintrin.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* Unmasked narrow EVEX forms with high registers in every operand slot. The
 * hash covers all 32 ZMM registers, the destination read as a ZMM in the
 * same block, the flags, MXCSR and the memory operand, so a wrong source
 * slot, a lost merge of bits 127:64, a nonzero upper half or a scratch
 * register left changed all show up as a different line than native. */

struct vl_case {
    void (*fn)(const uint8_t *, uint8_t *, uint8_t *);
    const char *name;
};
extern const struct vl_case vl_cases[];

static uint64_t
fnv(const uint8_t *p, size_t n, uint64_t h)
{
    for (size_t i = 0; i < n; ++i)
        h = (h ^ p[i]) * 0x100000001b3ULL;
    return h;
}

int
main(void)
{
    static uint8_t in[2048] __attribute__((aligned(64)));
    static uint8_t out[2176] __attribute__((aligned(64)));
    static uint8_t mem[192] __attribute__((aligned(64)));
    uint64_t x = 0x9e3779b97f4a7c15ULL;
    for (int i = 0; i < 256; ++i) {
        x ^= x << 13, x ^= x >> 7, x ^= x << 17;
        /* Finite doubles of both signs; the low half of each is a float too. */
        double d = (double)(int64_t)(x % 2000001) / 1024.0 - 900.0;
        memcpy(in + 8 * i, &d, 8);
    }
    for (int c = 0; vl_cases[c].fn != NULL; ++c) {
        for (int i = 0; i < 192; ++i)
            mem[i] = (uint8_t)(i * 37 + c);
        double m = 3.5 + c;
        memcpy(mem + 64, &m, 8);
        memset(out, 0, sizeof(out));
        _mm_setcsr(0x1f80);
        vl_cases[c].fn(in, out, mem);
        uint64_t *flags = (uint64_t *)(out + 2048);
        *flags &= 0x8d5;
        uint64_t h = fnv(out, sizeof(out), 0xcbf29ce484222325ULL);
        h = fnv(mem, sizeof(mem), h);
        printf("%016" PRIx64 " %s\n", h, vl_cases[c].name);
    }
    return 0;
}
