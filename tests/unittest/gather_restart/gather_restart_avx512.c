/* A qword-index gather whose second-half element faults restarts after the
 * SIGSEGV handler maps the page.  The restarted gather must leave every
 * merge-masked lane, in either half, with the destination's original value.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef void (*gather_t)(const int64_t *idx, const void *base, uint32_t *dst, unsigned mask);
void gather_qd_lo(const int64_t *, const void *, uint32_t *, unsigned);
void gather_qps_lo(const int64_t *, const void *, uint32_t *, unsigned);
void gather_qd_hi(const int64_t *, const void *, uint32_t *, unsigned);

static uint32_t *page;
static volatile int faults;

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    (void)sig, (void)ctx;
    if ((uint8_t *)si->si_addr < (uint8_t *)(page + 1024) ||
        (uint8_t *)si->si_addr >= (uint8_t *)(page + 2048))
        _exit(3);
    ++faults;
    mprotect(page + 1024, 4096, PROT_READ | PROT_WRITE);
    for (int i = 1024; i < 2048; ++i)
        page[i] = 0x77000000 + i;
}

int
main(void)
{
    static const struct {
        const char *name;
        gather_t fn;
    } forms[] = { { "vpgatherqd ymm1", gather_qd_lo },
                  { "vgatherqps ymm3", gather_qps_lo },
                  { "vpgatherqd ymm17", gather_qd_hi } };
    /* Lane 6 reads the second page; lanes 1, 4 and 7 are masked off. */
    static const int64_t idx[8] = { 1, 2, 3, 4, 5, 6, 1024 + 7, 9 };
    const unsigned mask = 0x6d;
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    page = mmap(NULL, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int fails = 0;
    for (unsigned f = 0; f < sizeof(forms) / sizeof(forms[0]); ++f) {
        for (int i = 0; i < 1024; ++i)
            page[i] = 0x11000000 + i;
        mprotect(page + 1024, 4096, PROT_NONE);
        faults = 0;
        uint32_t dst[8], want[8];
        for (int i = 0; i < 8; ++i)
            dst[i] = 0xdd000000 + i;
        forms[f].fn(idx, page, dst, mask);
        for (int i = 0; i < 8; ++i)
            want[i] = (mask >> i & 1) ? (idx[i] < 1024 ? 0x11000000 : 0x77000000) + (uint32_t)idx[i]
                                      : 0xdd000000 + i;
        int ok = faults > 0 && memcmp(dst, want, sizeof(dst)) == 0;
        printf("%-17s %s:", forms[f].name, ok ? "ok  " : "FAIL");
        for (int i = 0; i < 8; ++i)
            printf(" %08x", dst[i]);
        printf("%s\n", faults ? "" : " (no fault)");
        fails += !ok;
    }
    puts(fails ? "FAIL" : "PASS");
    return fails != 0;
}
