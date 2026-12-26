/* Scalar reference for VRCP14 and VRSQRT14, following Intel's recip14.c
 * ("Reference Implementations for IA Approximation Instructions", 2015), which
 * the SDM names as the numerically exact definition. Built without AVX-512 so
 * that dravx never rewrites the oracle. */
#include <stdint.h>
#include "rcp14_exact.h"

static const unsigned rcp_coeff[128] = {
    1009, 260119, 977, 256148, 949, 252296, 921, 248558, 893, 244929, 869, 241405, 843, 237981, 821, 234652,
    797,  231416, 777, 228266, 755, 225202, 735, 222220, 717, 219314, 699, 216485, 681, 213727, 663, 211038,
    647,  208417, 631, 205859, 617, 203364, 601, 200929, 587, 198551, 573, 196229, 561, 193960, 547, 191743,
    535,  189576, 523, 187458, 513, 185387, 501, 183360, 491, 181377, 479, 179439, 469, 177540, 459, 175681,
    451,  173860, 441, 172077, 433, 170330, 423, 168618, 415, 166940, 407, 165295, 399, 163682, 391, 162101,
    385,  160550, 377, 159027, 369, 157535, 363, 156069, 357, 154631, 349, 153219, 343, 151832, 337, 150470,
    331,  149133, 325, 147819, 319, 146528, 315, 145260, 309, 144012, 303, 142787, 299, 141582, 293, 140397,
    289,  139232, 285, 138085, 279, 136959, 275, 135853, 271, 134763, 267, 133689, 263, 132631, 259, 131589
};
static const unsigned rsqrt_coeff[128] = {
    1001, 520261, 707, 367881, 955, 512437, 675, 362349, 915, 504953, 647, 357056, 877, 497790, 619, 351992,
    841,  490922, 595, 347136, 807, 484331, 571, 342475, 775, 478001, 549, 337997, 747, 471909, 527, 333693,
    719,  466046, 509, 329545, 693, 460397, 491, 325551, 669, 454947, 473, 321697, 647, 449688, 457, 317977,
    625,  444606, 441, 314385, 603, 439694, 427, 310910, 585, 434939, 413, 307549, 567, 430335, 401, 304295,
    549,  425875, 389, 301139, 533, 421551, 377, 298079, 517, 417355, 365, 295115, 501, 413284, 355, 292237,
    487,  409329, 345, 289439, 473, 405487, 335, 286722, 461, 401748, 325, 284080, 449, 398111, 317, 281508,
    437,  394571, 309, 279006, 425, 391127, 301, 276569, 415, 387770, 293, 274195, 403, 384498, 285, 271882,
    393,  381307, 279, 269625, 385, 378194, 271, 267425, 375, 375155, 265, 265276, 367, 372190, 259, 263178
};
static unsigned table[128];

void
ref_init(void)
{
    for (int j = 0; j < 64; j++) {
        table[j] = rcp_coeff[2 * j] | (2 * rcp_coeff[2 * j + 1]) << 13;
        table[64 + j] = rsqrt_coeff[2 * j] | rsqrt_coeff[2 * j + 1] << 13;
    }
}

/* Compact scalar reference on the top 23 significand bits m23. */
static inline unsigned
core(unsigned j, unsigned m23, int root)
{
    unsigned e = table[j];
    int d = (int)((m23 >> (root ? 8 : 7)) & 1023) - 512;
    int t = (int)((e >> 6) & ~0x7fu) - (int)(e & 0x1fff) * d;
    return ((unsigned)t >> 2) & 0x7fff80; /* 16-bit fraction at bits 22..7 */
}

uint32_t
ref_rcp_s(uint32_t u, int ftz, int daz)
{
    uint32_t s = u & 0x80000000, a = u & 0x7fffffff;
    if (a > 0x7f800000)
        return u | 0x400000;
    if (a == 0x7f800000)
        return s;
    int ev = a >> 23;
    uint32_t m = a & 0x7fffff;
    if (ev == 0) {
        if (a == 0 || daz)
            return s | 0x7f800000;
        int k = __builtin_clz(m) - 8; /* shifts to bring the top bit to bit 23 */
        m = (m << k) & 0x7fffff;
        ev = 1 - k;
    }
    int pow2 = m == 0;
    int E = 253 - ev + pow2;
    uint32_t mant = pow2 ? 0 : core(m >> 17, m, 0);
    if (E >= 255)
        return s | 0x7f800000;
    if (E >= 1)
        return s | (uint32_t)E << 23 | mant;
    if (ftz)
        return s;
    return s | ((0x800000 | mant) >> (1 - E));
}

uint32_t
ref_rsqrt_s(uint32_t u, int daz)
{
    uint32_t s = u & 0x80000000, a = u & 0x7fffffff;
    if (a > 0x7f800000)
        return u | 0x400000;
    int ev = a >> 23;
    uint32_t m = a & 0x7fffff;
    if (ev == 0 && (a == 0 || daz))
        return s | 0x7f800000;
    if (s)
        return 0xffc00000;
    if (a == 0x7f800000)
        return 0;
    if (ev == 0) {
        int k = __builtin_clz(m) - 8;
        m = (m << k) & 0x7fffff;
        ev = 1 - k;
    }
    int odd = !(ev & 1);
    int n = (ev - 127) >> 1;
    int exact = m == 0 && !odd;
    uint32_t mant = exact ? 0 : core(64 + ((m >> 18) << 1 | odd), m, 1);
    return (uint32_t)(126 - n + exact) << 23 | mant;
}

uint64_t
ref_rcp_d(uint64_t u, int ftz, int daz)
{
    uint64_t s = u & 0x8000000000000000ull, a = u & 0x7fffffffffffffffull;
    if (a > 0x7ff0000000000000ull)
        return u | 0x8000000000000ull;
    if (a == 0x7ff0000000000000ull)
        return s;
    int ev = a >> 52;
    uint64_t m = a & 0xfffffffffffffull;
    if (ev == 0) {
        if (a == 0 || daz)
            return s | 0x7ff0000000000000ull;
        int k = __builtin_clzll(m) - 11;
        m = (m << k) & 0xfffffffffffffull;
        ev = 1 - k;
    }
    int pow2 = m == 0;
    int E = 2045 - ev + pow2;
    uint64_t mant = pow2 ? 0 : (uint64_t)core(m >> 46, m >> 29, 0) << 29;
    if (E >= 2047)
        return s | 0x7ff0000000000000ull;
    if (E >= 1)
        return s | (uint64_t)E << 52 | mant;
    if (ftz)
        return s;
    return s | ((0x10000000000000ull | mant) >> (1 - E));
}

uint64_t
ref_rsqrt_d(uint64_t u, int daz)
{
    uint64_t s = u & 0x8000000000000000ull, a = u & 0x7fffffffffffffffull;
    if (a > 0x7ff0000000000000ull)
        return u | 0x8000000000000ull;
    int ev = a >> 52;
    uint64_t m = a & 0xfffffffffffffull;
    if (ev == 0 && (a == 0 || daz))
        return s | 0x7ff0000000000000ull;
    if (s)
        return 0xfff8000000000000ull;
    if (a == 0x7ff0000000000000ull)
        return 0;
    if (ev == 0) {
        int k = __builtin_clzll(m) - 11;
        m = (m << k) & 0xfffffffffffffull;
        ev = 1 - k;
    }
    int odd = !(ev & 1);
    int n = (ev - 1023) >> 1;
    int exact = m == 0 && !odd;
    uint64_t mant = exact ? 0 : (uint64_t)core(64 + ((m >> 47) << 1 | odd), m >> 29, 1) << 29;
    return (uint64_t)(1022 - n + exact) << 52 | mant;
}
