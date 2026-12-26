#include <immintrin.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

typedef union { uint32_t u; float f; } fp32;
typedef union { uint64_t u; double f; } fp64;
typedef union { fp32 s[16]; fp64 d[8]; } vector;
typedef struct { vector value; unsigned csr; } result;
extern void reciprocal(const vector *, result *, unsigned);

/* The ISA specifies a relative error bound, not a particular approximation. */
static int valid(uint64_t input, uint64_t output, int wide, int root, int csr)
{
    uint64_t sign = wide ? 1ULL << 63 : 1ULL << 31;
    uint64_t normal = wide ? 1ULL << 52 : 1ULL << 23;
    uint64_t inf = wide ? 0x7ff0000000000000 : 0x7f800000;
    uint64_t mag = input & ~sign;
    if (mag > inf)
        return output == (input | (normal >> 1));
    if (!mag || (mag < normal && (csr & 64)))
        return output == ((input & sign) | inf);
    if (root && (input & sign))
        return output == (sign | inf | (normal >> 1));
    if (mag == inf)
        return output == (input & sign);
    long double x = wide ? (fp64){.u = input}.f : (fp32){.u = input}.f;
    long double y = wide ? (fp64){.u = output}.f : (fp32){.u = output}.f;
    long double exact = 1 / (root ? sqrtl(x) : x);
    if (isinf(wide ? (double)exact : (float)exact))
        return output == ((input & sign) | inf);
    if ((csr & 0x8000) && fabsl(exact) < (wide ? 0x1p-1022L : 0x1p-126L))
        return output == (input & sign);
    return fabsl(y / exact - 1) < 0x1p-14L;
}

int main(void)
{
    const uint64_t values[] = {
        0, 0x8000000080000000, 0x7ff000007f800000, 0xfff00000ff800000,
        0x7ff000017f800001, 0xfff80001ffc12345, 1, 0x000fffff007fffff,
        0x7fefffff7f7fffff, 0x0010000000800000, 0x4008000040400000, 0xc0140000c0a00000,
        0x401eabbc409ab301, 0x3faea3cd3eab9876, 0x800fffff807fffff, 0x3ff000003f800000
    };
    unsigned masks[] = { 0, 0xffff, 0xa531, 0x80fe };
    for (int n = 0; n < 16; n++) {
        vector in;
        for (int i = 0; i < 8; i++)
            in.d[i].u = values[(n + i) % 16];
        for (int m = 0; m < 4; m++) {
            for (int f = 0; f < 16; f++) {
                result out[10];
                unsigned csr = 0x1f92 | ((f & 1) << 6) | ((f & 2) << 14) | ((f >> 2) << 13);
                _mm_setcsr(csr);
                reciprocal(&in, out, masks[m]);
                _mm_setcsr(0x1f80);
                for (int j = 0; j < 10; j++) {
                    int wide = j & 1, width = wide ? 8 : 4;
                    int size = j < 4 ? 64 : j == 8 ? 32 : 16;
                    int scalar = j >= 4 && j < 8;
                    for (int i = 0; i < 64 / width; i++) {
                        int lane = j >= 8 ? 0 : i;
                        uint64_t x = wide ? in.d[lane].u : in.s[lane].u;
                        uint64_t y = wide ? out[j].value.d[i].u : out[j].value.s[i].u;
                        uint64_t old = wide ? in.d[i].u : in.s[i].u;
                        int ok = i * width >= size ? y == 0 : scalar && i ? y == old :
                            !(masks[m] & (1 << i)) ? y == (wide ? 0 : old) :
                            valid(x, y, wide, (j & 2) || j == 9, csr);
                        if (!ok || out[j].csr != csr) {
                            printf("%d/%d/%d case %d lane %d: %lx -> %lx csr %x != %x\n",
                                   n, m, f, j, i, x, y, out[j].csr, csr);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    puts("reciprocal and reciprocal square root: PASS");
    return 0;
}
