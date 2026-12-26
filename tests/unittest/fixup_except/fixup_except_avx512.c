/* VFIXUPIMM reports #IE and #ZE for the input classes its imm8 selects.  With
 * that exception unmasked, hardware raises SIGFPE before writing the
 * destination: si_code FPE_FLTINV for #IE (it wins over #ZE) or FPE_FLTDIV,
 * si_addr at the instruction, and the signal context shows the program's
 * registers and its MXCSR with the reported flags.  The handler masks all
 * exceptions and returns, so the instruction restarts and completes.
 *
 * Each packed form has one zero element, the last one, so the report must
 * gather every lane.  Imm8 9 reports #ZE for zero and #IE for +1.0; those
 * forms put the zero first and +1.0 last, so a 512-bit vector reports #ZE in
 * one half and #IE in the other, and must trap once with both.  The scalar
 * forms run once with element 0 reporting and once with only the elements
 * above it reporting, which must report nothing.  Every expectation is derived
 * from the architectural rules; any mismatch exits 1.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>

typedef uint32_t (*case_t)(const void *table, const void *src, const void *dst, uint32_t mxcsr, void *out);

#define FORMS(X, imm)                                                                      \
    X(ps, x, imm, 16, 4, 0)                                                                \
    X(ps, y, imm, 32, 4, 0) X(ps, z, imm, 64, 4, 0) X(pd, x, imm, 16, 8, 0) X(pd, y, imm, 32, 8, 0) \
        X(pd, z, imm, 64, 8, 0) X(ss, x, imm, 16, 4, 1) X(sd, x, imm, 16, 8, 1)
#define ALL(X) FORMS(X, 1) FORMS(X, 2) FORMS(X, 3) FORMS(X, 9)
#define DECLARE(t, w, imm, bytes, esize, scalar) \
    uint32_t fix_##t##_##w##_##imm(const void *, const void *, const void *, uint32_t, void *); \
    extern char fix_##t##_##w##_##imm##_at[];
ALL(DECLARE)
#define ENTRY(t, w, imm, bytes, esize, scalar) \
    { "vfixupimm" #t " " #w " imm " #imm, fix_##t##_##w##_##imm, fix_##t##_##w##_##imm##_at, imm, bytes, esize, scalar },
static const struct {
    const char *name;
    case_t fn;
    const char *at;
    int imm, bytes, esize, scalar;
} forms[] = { ALL(ENTRY) };

_Alignas(16) uint8_t pattern[16][16];
static _Alignas(64) uint8_t table[64], src[64], dst[64];

static volatile int sig_seen, sig_code, regs_ok;
static void *volatile sig_addr;
static volatile uint32_t sig_mxcsr;

static void
on_signal(int sig, siginfo_t *si, void *ctx)
{
    ucontext_t *uc = ctx;
    struct _libc_fpstate *fp = uc->uc_mcontext.fpregs;
    sig_seen = sig;
    sig_code = si->si_code;
    sig_addr = si->si_addr;
    sig_mxcsr = fp->mxcsr;
    regs_ok = memcmp(fp->_xmm[1].element, dst, 16) == 0 && memcmp(fp->_xmm[2].element, src, 16) == 0 &&
        memcmp(fp->_xmm[3].element, table, 16) == 0;
    for (int k = 4; k < 16; ++k)
        regs_ok = regs_ok && memcmp(fp->_xmm[k].element, pattern[k], 16) == 0;
    fp->mxcsr |= 0x1f80;
}

static unsigned
sum(const uint8_t *p)
{
    unsigned s = 0;
    for (int i = 0; i < 64; ++i)
        s = s * 31 + p[i];
    return s;
}

static void
put(int i, int esize, double v)
{
    float f = (float)v;
    if (esize == 4)
        memcpy(src + i * 4, &f, 4);
    else
        memcpy(src + i * 8, &v, 8);
}

int
main(void)
{
    static const uint32_t settings[] = { 0x1f80, 0x1f00, 0x1d80, 0x1d00 };
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_signal;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGFPE, &sa, NULL);
    for (int k = 0; k < 16; ++k)
        for (int b = 0; b < 16; ++b)
            pattern[k][b] = (uint8_t)(k * 16 + b);
    /* Positive finite inputs become 90.0, +1.0 becomes 0.5, zeros 1.0. */
    for (int i = 0; i < 64; i += 4) {
        uint32_t t = 0xc000ba00;
        memcpy(table + i, &t, 4);
    }
    for (int i = 0; i < 64; ++i)
        dst[i] = (uint8_t)(0xa0 + i);
    int fails = 0;
    for (unsigned c = 0; c < sizeof(forms) / sizeof(forms[0]); ++c) {
        int n = forms[c].bytes / forms[c].esize;
        for (int variant = 0; variant < (forms[c].scalar ? 2 : 1); ++variant) {
            int imm = forms[c].imm, total = 64 / forms[c].esize;
            uint32_t flags = 0;
            for (int i = 0; i < total; ++i) {
                double v = 2.0;
                if (forms[c].scalar && variant == 0)
                    v = i == 0 ? 0.0 : imm == 9 ? 1.0 : 2.0;
                else if (forms[c].scalar)
                    v = i == 0 ? 2.0 : i % 2 ? 0.0 : 1.0;
                else if (imm == 9)
                    v = i == 0 ? 0.0 : i == n - 1 ? 1.0 : 2.0;
                else if (i == n - 1)
                    v = 0.0;
                put(i, forms[c].esize, v);
                if (i < (forms[c].scalar ? 1 : n)) {
                    if (v == 0.0)
                        flags |= ((imm & 1) ? 4 : 0) | ((imm & 2) ? 1 : 0);
                    if (v == 1.0)
                        flags |= ((imm & 4) ? 4 : 0) | ((imm & 8) ? 1 : 0);
                }
            }
            _Alignas(64) uint8_t masked_out[64];
            for (unsigned s = 0; s < sizeof(settings) / sizeof(settings[0]); ++s) {
                uint32_t mx = settings[s], unmasked = flags & ~(mx >> 7) & 0x3f;
                _Alignas(64) uint8_t out[64];
                sig_seen = 0;
                uint32_t after = forms[c].fn(table, src, dst, mx, out);
                if (s == 0)
                    memcpy(masked_out, out, 64);
                printf("%-22s %s mxcsr %04x: ", forms[c].name, variant ? "upper" : "low  ", mx);
                if (sig_seen)
                    printf("signal %d code %d at %+ld, mxcsr %04x, regs %s; ", sig_seen, sig_code,
                           (long)((char *)sig_addr - forms[c].at), sig_mxcsr, regs_ok ? "kept" : "changed");
                printf("after %04x, result %08x\n", after, sum(out));
                int bad;
                if (unmasked == 0)
                    bad = sig_seen != 0 || after != (mx | flags);
                else
                    bad = sig_seen != SIGFPE || sig_code != ((unmasked & 1) ? FPE_FLTINV : FPE_FLTDIV) ||
                        sig_addr != forms[c].at || sig_mxcsr != (mx | flags) || !regs_ok ||
                        after != (mx | 0x1f80 | flags);
                if (bad || memcmp(out, masked_out, 64) != 0) {
                    printf("FAIL %s %s mxcsr %04x\n", forms[c].name, variant ? "upper" : "low", mx);
                    ++fails;
                }
            }
        }
    }
    puts(fails ? "FAIL" : "PASS");
    return fails != 0;
}
