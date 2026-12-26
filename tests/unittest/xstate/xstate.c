/* The program's own XSAVE family must save and restore the AVX-512 state it
 * sees: ZMM upper halves, ZMM16-31 and the opmask registers. Check the
 * registers after XRSTOR, the opmask, ZMM_Hi256 and Hi16_ZMM components of
 * the saved area (standard and compacted), XRSTOR of a component whose
 * XSTATE_BV bit is clear, and XRSTOR with a partial mask. The C code is built
 * without AVX so that only the assembly touches vector registers. */
#include <cpuid.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

enum { IMAGE = 32 * 64 + 8 * 8, KOFF = 32 * 64 };
extern void save_restore(int mode, void *area, const void *a, const void *b, void *saved,
                         void *restored);
extern void restore_masked(const void *area, const void *pattern, void *out, unsigned rfbm);

static uint8_t a[IMAGE], b[IMAGE], saved[IMAGE], restored[IMAGE], out[IMAGE];
static uint8_t area[8192] __attribute__((aligned(64))), area2[8192] __attribute__((aligned(64)));
static uint32_t std_off[64], size[64], align64[64];
static uint64_t xcr0;
static int fails;

static void
check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "PASS" : "FAIL");
    fails += !ok;
}

/* Compare one register image against the expected one, component by component. */
static void
compare(const char *what, const uint8_t *got, const uint8_t *want)
{
    char name[128];
    int low = 1, upper = 1, high = 1, k = 1;
    for (int r = 0; r < 16; ++r) {
        low &= memcmp(got + r * 64, want + r * 64, 32) == 0;
        upper &= memcmp(got + r * 64 + 32, want + r * 64 + 32, 32) == 0;
    }
    high = memcmp(got + 16 * 64, want + 16 * 64, 16 * 64) == 0;
    k = memcmp(got + KOFF, want + KOFF, 64) == 0;
    snprintf(name, sizeof(name), "%s zmm0-15 low", what);
    check(name, low);
    snprintf(name, sizeof(name), "%s zmm0-15 upper", what);
    check(name, upper);
    snprintf(name, sizeof(name), "%s zmm16-31", what);
    check(name, high);
    snprintf(name, sizeof(name), "%s k0-7", what);
    check(name, k);
}

/* Offset of component i in the area, standard or compacted. */
static uint32_t
offset(const uint8_t *buf, int i)
{
    uint64_t xcomp;
    memcpy(&xcomp, buf + 520, 8);
    if (!(xcomp >> 63))
        return std_off[i];
    uint32_t off = 576;
    for (int j = 2; j < i; ++j) {
        if (xcomp & (1ULL << j)) {
            if (align64[j])
                off = (off + 63) & ~63u;
            off += size[j];
        }
    }
    return align64[i] ? (off + 63) & ~63u : off;
}

static void
check_area(const char *what, const uint8_t *buf)
{
    char name[128];
    uint64_t bv;
    memcpy(&bv, buf + 512, 8);
    snprintf(name, sizeof(name), "%s XSTATE_BV opmask/ZMM_Hi256/Hi16_ZMM", what);
    check(name, (bv & 0xe0) == 0xe0);
    snprintf(name, sizeof(name), "%s saved opmask", what);
    check(name, memcmp(buf + offset(buf, 5), a + KOFF, 64) == 0);
    int ok = 1;
    for (int r = 0; r < 16; ++r)
        ok &= memcmp(buf + offset(buf, 6) + r * 32, a + r * 64 + 32, 32) == 0;
    snprintf(name, sizeof(name), "%s saved ZMM_Hi256", what);
    check(name, ok);
    snprintf(name, sizeof(name), "%s saved Hi16_ZMM", what);
    check(name, memcmp(buf + offset(buf, 7), a + 16 * 64, 1024) == 0);
}

int
main(void)
{
    uint32_t eax, ebx, ecx, edx;
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    if (!(ebx & (1u << 16)))
        return 0; /* no AVX-512F */
    uint32_t lo, hi;
    __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    xcr0 = ((uint64_t)hi << 32) | lo;
    if ((xcr0 & 0xe6) != 0xe6)
        return 0;
    for (int i = 2; i < 64; ++i) {
        if (!(xcr0 & (1ULL << i)))
            continue;
        __cpuid_count(0xd, i, eax, ebx, ecx, edx);
        size[i] = eax;
        std_off[i] = ebx;
        align64[i] = (ecx >> 1) & 1;
    }
    __cpuid_count(0xd, 0, eax, ebx, ecx, edx);
    if (ebx > sizeof(area))
        return 1;
    for (int i = 0; i < IMAGE; ++i) {
        a[i] = (uint8_t)(i * 37 + 11) | 1;
        b[i] = (uint8_t)(i * 91 + 5) | 2;
    }
    uint8_t *low = mmap(NULL, sizeof(area), PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    if (low == MAP_FAILED)
        return 1;
    static const char *const modes[] = { "xsave", "xsavec", "xsaveopt", "addr32 xsave" };
    for (int mode = 0; mode < 4; ++mode) {
        char name[64];
        uint8_t *buf = mode == 3 ? low : area;
        memset(buf, 0, sizeof(area));
        save_restore(mode, buf, a, b, saved, restored);
        snprintf(name, sizeof(name), "%s loaded", modes[mode]);
        compare(name, saved, a);
        snprintf(name, sizeof(name), "%s+xrstor", modes[mode]);
        compare(name, restored, a);
        check_area(modes[mode], buf);
    }

    /* Hot enough to become a trace. */
    int hot = 1;
    for (int i = 0; i < 300; ++i) {
        memset(area, 0, sizeof(area));
        save_restore(i % 3, area, a, b, saved, restored);
        hot &= memcmp(restored, a, IMAGE) == 0;
    }
    check("traced save and restore", hot);

    /* A clear XSTATE_BV bit restores the initial state: zero upper halves. */
    memset(area, 0, sizeof(area));
    save_restore(0, area, a, b, saved, restored);
    memcpy(area2, area, sizeof(area));
    area2[512] &= ~0x40;
    restore_masked(area2, b, out, ~0u);
    uint8_t want[IMAGE];
    memcpy(want, a, IMAGE);
    for (int r = 0; r < 16; ++r)
        memset(want + r * 64 + 32, 0, 32);
    compare("xrstor init ZMM_Hi256", out, want);

    /* Components outside the mask keep their current value. */
    restore_masked(area, b, out, ~0xa0u);
    memcpy(want, a, IMAGE);
    memcpy(want + 16 * 64, b + 16 * 64, 1024);
    memcpy(want + KOFF, b + KOFF, 64);
    compare("xrstor without opmask/Hi16_ZMM", out, want);
    return fails != 0;
}
