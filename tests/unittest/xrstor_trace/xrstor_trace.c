/* A VEX write zeroes a ZMM register's upper half even right after an XRSTOR
 * loaded a nonzero one. The loop runs hot enough to become a trace, which
 * -store_translations rewrites as one list: that list must not carry what it
 * knew about the upper half across the XRSTOR. */
#include <cpuid.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void trloop(const void *ymm, void *area, void *out, int n);

int
main(void)
{
    static _Alignas(64) uint8_t y[32], area[4096], out[64];
    unsigned sz, off, c, d;
    __cpuid_count(0xd, 6, sz, off, c, d);
    for (int i = 0; i < 32; ++i)
        y[i] = (uint8_t)(i + 1);
    uint64_t bv = 0x40;
    memcpy(area + 512, &bv, 8);
    memset(area + off + 32, 0x5a, 32); /* zmm1 bits 511:256 */
    int bad = 0;
    for (int n = 1; n <= 200; n *= 2) {
        memset(out, 0, 64);
        trloop(y, area, out, n);
        int nz = 0;
        for (int i = 32; i < 64; ++i)
            nz |= out[i] != 0;
        bad += nz;
    }
    printf("zmm1 upper after VEX write following XRSTOR: %s\n", bad ? "FAIL" : "PASS");
    return bad != 0;
}
