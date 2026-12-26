#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern int perm2(const void *, void *, const void *, unsigned);
extern void perm1(const void *, void *, const void *, unsigned);

int main(void)
{
    unsigned char tables[128], out[49][64];
    struct { uint32_t d[16]; uint64_t q[8]; } idx;
    for (int i = 0; i < 128; ++i)
        tables[i] = i + 1;
    for (unsigned seed = 0; seed < 32; ++seed) {
        unsigned mask = 0xb436 ^ (seed * 777);
        for (int i = 0; i < 16; ++i) {
            idx.d[i] = 0xf0100000u + seed + i * 11;
            if (i < 8)
                idx.q[i] = UINT64_C(0x87654321ffe00000) + seed + i * 7;
        }
        if (perm2(tables, out, &idx, mask))
            return 1;
        for (int row = 0; row < 48; ++row) {
            int width = row < 24 ? 4 : 8;
            int lanes = (16 << (row / 4 % 3)) / width;
            int mode = row % 4;
            unsigned char *indices = (unsigned char *)&idx + (width == 8 ? 64 : 0);
            unsigned char expected[64] = { 0 };
            for (int i = 0; i < lanes; ++i) {
                int sel = indices[i * width] & (2 * lanes - 1);
                int j = (sel % lanes) * width;
                unsigned char *a = mode == 3 ? tables + 64 : tables;
                unsigned char *b = mode == 3 ? indices : tables + 64;
                if (mode < 2 && !(mask & (1U << i))) {
                    if (mode == 0)
                        memcpy(expected + i * width, indices + i * width, width);
                } else
                    memcpy(expected + i * width, sel < lanes ? a + j : b + (mode == 2 ? 0 : j), width);
            }
            if (memcmp(out[row], expected, 64)) {
                printf("seed %u row %d\n", seed, row);
                return 1;
            }
        }
        unsigned char expected[64] = { 0 };
        for (int i = 0; i < 4; ++i) {
            int sel = idx.q[i] & 7;
            memcpy(expected + 8 * i, tables + (sel / 4) * 64 + (sel % 4) * 8, 8);
        }
        if (memcmp(out[48], expected, 64)) {
            printf("unmasked vpermt2q seed %u\n", seed);
            return 1;
        }
        perm1(tables, out, &idx, mask);
        for (int row = 0; row < 8; ++row) {
            int width = row < 2 ? 4 : 8;
            int lanes = (row & 1 ? 32 : 64) / width;
            unsigned char *indices = (unsigned char *)&idx + (width == 8 ? 64 : 0);
            unsigned char expected[64] = { 0 };
            for (int i = 0; i < lanes; ++i) {
                int sel = indices[i * width] & (lanes - 1);
                if (row >= 4 && row < 6)
                    sel = (i & 4) + ((0x9c >> ((i % 4) * 2)) & 3);
                if (row >= 6)
                    sel = 0;
                if (mask & (1U << i))
                    memcpy(expected + i * width, tables + sel * width, width);
                else if (!(row & 1))
                    memcpy(expected + i * width, tables + i * width, width);
            }
            if (memcmp(out[row], expected, 64)) {
                printf("single-table seed %u row %d\n", seed, row);
                return 1;
            }
        }
    }
    puts("single- and two-table permutations: PASS");
    return 0;
}
