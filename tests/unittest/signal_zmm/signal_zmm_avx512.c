#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Signal delivery saves the interrupted program's ZMM and opmask registers,
 * and sigreturn restores them, whatever the handler did to them. A handler
 * that leaves with siglongjmp keeps its own values. */

extern void set_state(const void *pattern);
extern void get_state(void *out);
extern void clobber_state(const void *pattern);

static uint8_t app[64], usr1[64], usr2[64];
static sigjmp_buf jump;
static int nest, leave;

static int fails;

/* Print the registers and compare them with the program's values (app) or a
 * handler's (any other pattern, which fills all four registers). */
static void
show(const char *what, const uint8_t *want)
{
    uint8_t s[200], e[200];
    get_state(s);
    memset(e, want[0], sizeof(e));
    if (want == app)
        memset(e + 96, 0, 32); /* VEX zeroed bits 511:256 of ZMM2 */
    printf("%s: zmm1 %02x/%02x zmm2 %02x/%02x zmm17 %02x/%02x k1 %016llx\n", what, s[0], s[32],
           s[64], s[96], s[128], s[160], (unsigned long long)*(uint64_t *)(s + 192));
    if (memcmp(s, e, 200) != 0) {
        printf("FAIL: %s\n", what);
        ++fails;
    }
}

static void
on_usr2(int sig)
{
    clobber_state(usr2);
}

static void
on_usr1(int sig)
{
    clobber_state(usr1);
    if (nest) {
        raise(SIGUSR2);
        show("  after nested handler", usr1);
    }
    if (leave)
        siglongjmp(jump, 1);
}

int
main(void)
{
    memset(app, 0x3c, sizeof(app));
    memset(usr1, 0xab, sizeof(usr1));
    memset(usr2, 0x5e, sizeof(usr2));
    signal(SIGUSR1, on_usr1);
    signal(SIGUSR2, on_usr2);
    for (int c = 0; c < 3; ++c) {
        nest = c == 1;
        leave = c == 2;
        printf("%s\n", c == 0 ? "return" : c == 1 ? "nested" : "siglongjmp");
        if (sigsetjmp(jump, 1) == 0) {
            set_state(app);
            raise(SIGUSR1);
        }
        show("  after", leave ? usr1 : app);
    }
    puts(fails ? "FAIL" : "PASS");
    return fails != 0;
}
