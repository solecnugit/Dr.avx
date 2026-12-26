/* VRCP14 and VRSQRT14 must return the exact bits the SDM defines (Intel's
 * reference implementation, rcp14_ref.c), not merely a value within 2^-14:
 * SVML's asin, acos and tan refine these approximations with Newton steps, so
 * any other approximation changes their last bits.
 *
 * Bulk: packed zmm forms over large sets of inputs in all four FTZ/DAZ modes,
 * with RC set to round up (the instructions ignore RC). "full" as the first
 * argument checks every 32-bit pattern. Forms: every width, PS/PD and SS/SD,
 * register, memory and broadcast sources, merge and zero masking, and
 * registers above zmm15. Prints MISMATCH lines and exits 1 on any difference. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rcp14_exact.h"

static const unsigned modes[4] = { 0x5f80, 0xdf80, 0x5fc0, 0xdfc0 }; /* RC up; FTZ, DAZ */
static unsigned dflt = 0x1f80;
static unsigned long long failures;

#define BULK(name, insn)                                                                 \
    static void name(const void *in, void *out, size_t n, unsigned csr)                  \
    {                                                                                    \
        __asm__ volatile("ldmxcsr %3\n"                                                  \
                         "1:\n"                                                          \
                         "vmovups (%0), %%zmm1\n" insn "\n"                              \
                         "vmovups %%zmm17, (%1)\n"                                       \
                         "add $64, %0\n"                                                 \
                         "add $64, %1\n"                                                 \
                         "sub $64, %2\n"                                                 \
                         "jnz 1b\n"                                                      \
                         "ldmxcsr %4\n"                                                  \
                         : "+r"(in), "+r"(out), "+r"(n)                                  \
                         : "m"(csr), "m"(dflt)                                           \
                         : "xmm1", "xmm17", "memory", "cc");                             \
    }
BULK(bulk_rcp_ps, "vrcp14ps %%zmm1, %%zmm17")
BULK(bulk_rsqrt_ps, "vrsqrt14ps %%zmm1, %%zmm17")
BULK(bulk_rcp_pd, "vrcp14pd %%zmm1, %%zmm17")
BULK(bulk_rsqrt_pd, "vrsqrt14pd %%zmm1, %%zmm17")

#define CHUNK (1 << 20)
static uint32_t in32[CHUNK], out32[CHUNK];
static uint64_t in64[CHUNK], out64[CHUNK];

static void
check32(int root, size_t n, int mi)
{
    unsigned csr = modes[mi];
    int ftz = csr & 0x8000, daz = csr & 0x40;
    (root ? bulk_rsqrt_ps : bulk_rcp_ps)(in32, out32, n * 4, csr);
    for (size_t i = 0; i < n; i++) {
        uint32_t want = root ? ref_rsqrt_s(in32[i], daz) : ref_rcp_s(in32[i], ftz, daz);
        if (out32[i] != want && failures++ < 20)
            printf("MISMATCH %s mxcsr=%04x in=%08x got=%08x want=%08x\n",
                   root ? "vrsqrt14ps" : "vrcp14ps", csr, in32[i], out32[i], want);
    }
}

static void
check64(int root, size_t n, int mi)
{
    unsigned csr = modes[mi];
    int ftz = csr & 0x8000, daz = csr & 0x40;
    (root ? bulk_rsqrt_pd : bulk_rcp_pd)(in64, out64, n * 8, csr);
    for (size_t i = 0; i < n; i++) {
        uint64_t want = root ? ref_rsqrt_d(in64[i], daz) : ref_rcp_d(in64[i], ftz, daz);
        if (out64[i] != want && failures++ < 20)
            printf("MISMATCH %s mxcsr=%04x in=%016llx got=%016llx want=%016llx\n",
                   root ? "vrsqrt14pd" : "vrcp14pd", csr, (unsigned long long)in64[i],
                   (unsigned long long)out64[i], (unsigned long long)want);
    }
}

static uint64_t rng = 88172645463325252ull;
static uint64_t
next(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
}

static unsigned long long checked;

/* Every fraction of the given sign and exponent. */
static void
sweep32(uint32_t top9)
{
    for (uint32_t base = 0; base < (1u << 23); base += CHUNK) {
        for (uint32_t i = 0; i < CHUNK; i++)
            in32[i] = top9 << 23 | (base + i);
        for (int mi = 0; mi < 4; mi++)
            for (int root = 0; root < 2; root++)
                check32(root, CHUNK, mi);
        checked += CHUNK;
    }
}

static void
bulk(int full)
{
    if (full) {
        for (uint32_t top9 = 0; top9 < 512; top9++)
            sweep32(top9);
    } else {
        /* Denormals, the smallest normals, [0.5, 4), exponents whose
         * reciprocal is denormal, the largest normals, and Inf/NaN. */
        static const int exps[] = { 0, 1, 2, 126, 127, 128, 129, 252, 253, 254, 255 };
        for (int s = 0; s < 2; s++)
            for (unsigned e = 0; e < sizeof(exps) / sizeof(exps[0]); e++)
                sweep32((uint32_t)s << 8 | exps[e]);
        /* All exponents and signs, with every 16-bit fraction prefix once. */
        for (uint32_t top9 = 0; top9 < 512; top9 += 16) {
            for (uint32_t i = 0; i < CHUNK; i++) {
                uint32_t t = top9 + (i >> 16);
                in32[i] = t << 23 | (i & 0xffff) << 7 | (uint32_t)(next() & 0x7f);
            }
            for (int mi = 0; mi < 4; mi++)
                for (int root = 0; root < 2; root++)
                    check32(root, CHUNK, mi);
            checked += CHUNK;
        }
    }
    /* Doubles: every exponent and sign, with random, zero, short and
     * all-ones-tail fractions. */
    for (int pass = 0; pass < (full ? 64 : 4); pass++) {
        for (uint32_t i = 0; i < CHUNK; i++) {
            uint64_t r = next(), ex = (i + pass) % 2048, f = r & 0xfffffffffffffull;
            switch ((r >> 52) & 7) {
            case 0: f = 0; break;
            case 1: f &= 0xffffull << 36; break;
            case 2: f |= 0xfffffffffull; break;
            case 3: f = (r >> 56) & 0xf; break;
            default: break;
            }
            in64[i] = (r & 0x8000000000000000ull) | ex << 52 | f;
        }
        for (int mi = 0; mi < 4; mi++)
            for (int root = 0; root < 2; root++)
                check64(root, CHUNK, mi);
        checked += CHUNK;
    }
}

/* Forms: dst starts as old, scalar forms take the upper elements from src1. */
typedef struct {
    uint8_t b[64];
} vec;
typedef void (*form_fn)(const vec *src, vec *dst, const vec *src1, unsigned mask, unsigned csr,
                        unsigned *after);

/* The instructions never set MXCSR flags; *after is MXCSR right after one. */
#define FORM(name, insn)                                                                 \
    static void name(const vec *src, vec *dst, const vec *src1, unsigned mask, unsigned csr, \
                     unsigned *after)                                                    \
    {                                                                                    \
        __asm__ volatile("ldmxcsr %3\n"                                                  \
                         "kmovw %2, %%k1\n"                                              \
                         "vmovdqu64 (%1), %%zmm19\n"                                     \
                         "vmovdqu64 (%4), %%zmm28\n"                                     \
                         "vmovdqu64 (%0), %%zmm5\n"                                      \
                         "vmovdqu64 (%0), %%zmm22\n" insn "\n"                           \
                         "stmxcsr (%6)\n"                                                \
                         "vmovdqu64 %%zmm19, (%1)\n"                                     \
                         "ldmxcsr %5\n"                                                  \
                         :                                                               \
                         : "r"(src), "r"(dst), "r"(mask), "m"(csr), "r"(src1), "m"(dflt), \
                           "r"(after)                                                    \
                         : "xmm5", "xmm19", "xmm22", "xmm28", "k1", "memory");           \
    }

/* Kind: 0 reg, 1 mem, 2 broadcast. */
typedef struct {
    const char *name;
    form_fn fn;
    int root, wide, scalar, bytes, kind, masked, zero;
} form;

FORM(rcp14ps_z, "vrcp14ps %%zmm22, %%zmm19")
FORM(rcp14ps_y, "vrcp14ps %%ymm5, %%ymm19")
FORM(rcp14ps_x, "vrcp14ps %%xmm22, %%xmm19")
FORM(rcp14ps_zm, "vrcp14ps (%0), %%zmm19")
FORM(rcp14ps_ym, "vrcp14ps (%0), %%ymm19%{%%k1%}")
FORM(rcp14ps_xmz, "vrcp14ps (%0), %%xmm19%{%%k1%}%{z%}")
FORM(rcp14ps_zb, "vrcp14ps (%0)%{1to16%}, %%zmm19")
FORM(rcp14ps_ybz, "vrcp14ps (%0)%{1to8%}, %%ymm19%{%%k1%}%{z%}")
FORM(rcp14ps_xb, "vrcp14ps (%0)%{1to4%}, %%xmm19%{%%k1%}")
FORM(rcp14ps_zk, "vrcp14ps %%zmm5, %%zmm19%{%%k1%}")
FORM(rcp14ps_zkz, "vrcp14ps %%zmm22, %%zmm19%{%%k1%}%{z%}")
FORM(rsqrt14ps_z, "vrsqrt14ps %%zmm22, %%zmm19")
FORM(rsqrt14ps_y, "vrsqrt14ps %%ymm5, %%ymm19")
FORM(rsqrt14ps_x, "vrsqrt14ps %%xmm22, %%xmm19")
FORM(rsqrt14ps_zm, "vrsqrt14ps (%0), %%zmm19")
FORM(rsqrt14ps_ym, "vrsqrt14ps (%0), %%ymm19%{%%k1%}")
FORM(rsqrt14ps_xmz, "vrsqrt14ps (%0), %%xmm19%{%%k1%}%{z%}")
FORM(rsqrt14ps_zb, "vrsqrt14ps (%0)%{1to16%}, %%zmm19")
FORM(rsqrt14ps_ybz, "vrsqrt14ps (%0)%{1to8%}, %%ymm19%{%%k1%}%{z%}")
FORM(rsqrt14ps_xb, "vrsqrt14ps (%0)%{1to4%}, %%xmm19%{%%k1%}")
FORM(rsqrt14ps_zk, "vrsqrt14ps %%zmm5, %%zmm19%{%%k1%}")
FORM(rsqrt14ps_zkz, "vrsqrt14ps %%zmm22, %%zmm19%{%%k1%}%{z%}")
FORM(rcp14pd_z, "vrcp14pd %%zmm22, %%zmm19")
FORM(rcp14pd_y, "vrcp14pd %%ymm5, %%ymm19")
FORM(rcp14pd_x, "vrcp14pd %%xmm22, %%xmm19")
FORM(rcp14pd_zm, "vrcp14pd (%0), %%zmm19")
FORM(rcp14pd_ym, "vrcp14pd (%0), %%ymm19%{%%k1%}")
FORM(rcp14pd_xmz, "vrcp14pd (%0), %%xmm19%{%%k1%}%{z%}")
FORM(rcp14pd_zb, "vrcp14pd (%0)%{1to8%}, %%zmm19")
FORM(rcp14pd_ybz, "vrcp14pd (%0)%{1to4%}, %%ymm19%{%%k1%}%{z%}")
FORM(rcp14pd_xb, "vrcp14pd (%0)%{1to2%}, %%xmm19%{%%k1%}")
FORM(rcp14pd_zk, "vrcp14pd %%zmm5, %%zmm19%{%%k1%}")
FORM(rcp14pd_zkz, "vrcp14pd %%zmm22, %%zmm19%{%%k1%}%{z%}")
FORM(rsqrt14pd_z, "vrsqrt14pd %%zmm22, %%zmm19")
FORM(rsqrt14pd_y, "vrsqrt14pd %%ymm5, %%ymm19")
FORM(rsqrt14pd_x, "vrsqrt14pd %%xmm22, %%xmm19")
FORM(rsqrt14pd_zm, "vrsqrt14pd (%0), %%zmm19")
FORM(rsqrt14pd_ym, "vrsqrt14pd (%0), %%ymm19%{%%k1%}")
FORM(rsqrt14pd_xmz, "vrsqrt14pd (%0), %%xmm19%{%%k1%}%{z%}")
FORM(rsqrt14pd_zb, "vrsqrt14pd (%0)%{1to8%}, %%zmm19")
FORM(rsqrt14pd_ybz, "vrsqrt14pd (%0)%{1to4%}, %%ymm19%{%%k1%}%{z%}")
FORM(rsqrt14pd_xb, "vrsqrt14pd (%0)%{1to2%}, %%xmm19%{%%k1%}")
FORM(rsqrt14pd_zk, "vrsqrt14pd %%zmm5, %%zmm19%{%%k1%}")
FORM(rsqrt14pd_zkz, "vrsqrt14pd %%zmm22, %%zmm19%{%%k1%}%{z%}")
FORM(rcp14ss_r, "vrcp14ss %%xmm22, %%xmm28, %%xmm19")
FORM(rcp14ss_m, "vrcp14ss (%0), %%xmm28, %%xmm19")
FORM(rcp14ss_rk, "vrcp14ss %%xmm5, %%xmm28, %%xmm19%{%%k1%}")
FORM(rcp14ss_mkz, "vrcp14ss (%0), %%xmm28, %%xmm19%{%%k1%}%{z%}")
FORM(rsqrt14ss_r, "vrsqrt14ss %%xmm22, %%xmm28, %%xmm19")
FORM(rsqrt14ss_m, "vrsqrt14ss (%0), %%xmm28, %%xmm19")
FORM(rsqrt14ss_rk, "vrsqrt14ss %%xmm5, %%xmm28, %%xmm19%{%%k1%}")
FORM(rsqrt14ss_mkz, "vrsqrt14ss (%0), %%xmm28, %%xmm19%{%%k1%}%{z%}")
FORM(rcp14sd_r, "vrcp14sd %%xmm22, %%xmm28, %%xmm19")
FORM(rcp14sd_m, "vrcp14sd (%0), %%xmm28, %%xmm19")
FORM(rcp14sd_rk, "vrcp14sd %%xmm5, %%xmm28, %%xmm19%{%%k1%}")
FORM(rcp14sd_mkz, "vrcp14sd (%0), %%xmm28, %%xmm19%{%%k1%}%{z%}")
FORM(rsqrt14sd_r, "vrsqrt14sd %%xmm22, %%xmm28, %%xmm19")
FORM(rsqrt14sd_m, "vrsqrt14sd (%0), %%xmm28, %%xmm19")
FORM(rsqrt14sd_rk, "vrsqrt14sd %%xmm5, %%xmm28, %%xmm19%{%%k1%}")
FORM(rsqrt14sd_mkz, "vrsqrt14sd (%0), %%xmm28, %%xmm19%{%%k1%}%{z%}")

#define P(op, root, wide)                                                                       \
    { #op "_z", op##_z, root, wide, 0, 64, 0, 0, 0 }, { #op "_y", op##_y, root, wide, 0, 32, 0, 0, 0 }, \
    { #op "_x", op##_x, root, wide, 0, 16, 0, 0, 0 }, { #op "_zm", op##_zm, root, wide, 0, 64, 1, 0, 0 }, \
    { #op "_ym", op##_ym, root, wide, 0, 32, 1, 1, 0 }, { #op "_xmz", op##_xmz, root, wide, 0, 16, 1, 1, 1 }, \
    { #op "_zb", op##_zb, root, wide, 0, 64, 2, 0, 0 }, { #op "_ybz", op##_ybz, root, wide, 0, 32, 2, 1, 1 }, \
    { #op "_xb", op##_xb, root, wide, 0, 16, 2, 1, 0 }, { #op "_zk", op##_zk, root, wide, 0, 64, 0, 1, 0 }, \
    { #op "_zkz", op##_zkz, root, wide, 0, 64, 0, 1, 1 }
#define S(op, root, wide)                                                                       \
    { #op "_r", op##_r, root, wide, 1, 16, 0, 0, 0 }, { #op "_m", op##_m, root, wide, 1, 16, 1, 0, 0 }, \
    { #op "_rk", op##_rk, root, wide, 1, 16, 0, 1, 0 }, { #op "_mkz", op##_mkz, root, wide, 1, 16, 1, 1, 1 }

static const form forms[] = {
    P(rcp14ps, 0, 0), P(rsqrt14ps, 1, 0), P(rcp14pd, 0, 1), P(rsqrt14pd, 1, 1),
    S(rcp14ss, 0, 0), S(rsqrt14ss, 1, 0), S(rcp14sd, 0, 1), S(rsqrt14sd, 1, 1),
};

static uint64_t
expect(int root, int wide, uint64_t x, unsigned csr)
{
    int ftz = csr & 0x8000, daz = csr & 0x40;
    if (wide)
        return root ? ref_rsqrt_d(x, daz) : ref_rcp_d(x, ftz, daz);
    return root ? ref_rsqrt_s((uint32_t)x, daz) : ref_rcp_s((uint32_t)x, ftz, daz);
}

static void
check_forms(void)
{
    static const uint32_t s32[] = { 0x3f800000, 0x40400000, 0x00000000, 0x80000000, 0x7f800000,
                                    0xff800000, 0x7fa00001, 0xffc12345, 0x00000001, 0x007fffff,
                                    0x7f7fffff, 0x3eab9876, 0xc0a00000, 0x00200001, 0x7f000000,
                                    0x409ab301 };
    static const uint64_t s64[] = { 0x3ff0000000000000ull, 0x4008000000000000ull, 0x8000000000000000ull,
                                    0x7ff0000000000000ull, 0xfff8000000012345ull, 0x0000000000000001ull,
                                    0x000fffffffffffffull, 0x7fefffffffffffffull, 0x3faea3cd12345678ull,
                                    0xc014000000000000ull, 0x7fe0000000000000ull, 0x0004000000000001ull };
    static const unsigned masks[] = { 0xffff, 0xa5c3, 0x5a3c, 0x0001, 0xfffe };
    for (unsigned f = 0; f < sizeof(forms) / sizeof(forms[0]); f++) {
        const form *fm = &forms[f];
        int w = fm->wide ? 8 : 4, lanes = fm->bytes / w;
        for (int rot = 0; rot < 16; rot++) {
            for (int mi = 0; mi < 4; mi++) {
                vec src, dst, old, src1, want;
                for (int i = 0; i < 16; i++) {
                    if (fm->wide) {
                        if (i < 8)
                            ((uint64_t *)src.b)[i] = s64[(i + rot) % 12];
                    } else
                        ((uint32_t *)src.b)[i] = s32[(i + rot) % 16];
                    ((uint32_t *)old.b)[i] = 0x5a5a0000u + i * 0x1111u + rot;
                    ((uint32_t *)src1.b)[i] = 0xc3c30000u + i * 0x0101u + rot;
                }
                unsigned mask = fm->masked ? masks[(rot + mi) % 5] : 0xffff;
                dst = old;
                unsigned after;
                fm->fn(&src, &dst, &src1, mask, modes[mi], &after);
                if (after != modes[mi] && failures++ < 40)
                    printf("MISMATCH %s rot=%d mxcsr=%04x became %04x\n", fm->name, rot, modes[mi], after);
                memset(&want, 0, sizeof(want));
                for (int i = 0; i < (fm->scalar ? 1 : lanes); i++) {
                    uint64_t x;
                    int j = fm->kind == 2 ? 0 : i;
                    memcpy(&x, src.b + j * w, w);
                    uint64_t r = expect(fm->root, fm->wide, x, modes[mi]);
                    if (!(mask >> i & 1))
                        r = 0;
                    if (!(mask >> i & 1) && !fm->zero)
                        memcpy(&r, old.b + i * w, w);
                    memcpy(want.b + i * w, &r, w);
                }
                if (fm->scalar)
                    memcpy(want.b + w, src1.b + w, 16 - w);
                if (memcmp(&want, &dst, sizeof(want)) != 0 && failures++ < 40) {
                    printf("MISMATCH %s rot=%d mxcsr=%04x mask=%04x\n  got ", fm->name, rot, modes[mi], mask);
                    for (int i = 15; i >= 0; i--)
                        printf("%08x", ((uint32_t *)dst.b)[i]);
                    printf("\n want ");
                    for (int i = 15; i >= 0; i--)
                        printf("%08x", ((uint32_t *)want.b)[i]);
                    printf("\n");
                }
            }
        }
    }
    printf("forms: %u checked\n", (unsigned)(sizeof(forms) / sizeof(forms[0])));
}

int
main(int argc, char **argv)
{
    ref_init();
    check_forms();
    bulk(argc > 1 && strcmp(argv[1], "full") == 0);
    printf("bulk: %llu inputs per opcode and MXCSR mode\n", checked);
    printf("%s: %llu mismatches\n", failures ? "FAIL" : "PASS", failures);
    return failures != 0;
}
