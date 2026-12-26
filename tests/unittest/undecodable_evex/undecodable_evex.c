/* Runs one AVX512_FP16 instruction (EVEX map 5), which DR's decoder does not
 * know. Natively it prints PASS on a host with AVX512_FP16 and SIGILL on one
 * without. Under dravx it must stop with
 * "dravx: unimplemented vEVEX.MAP5.58 at ..." instead of a forged SIGILL.
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static void
on_sigill(int sig)
{
    puts("SIGILL");
    exit(2);
}

int
main(void)
{
    signal(SIGILL, on_sigill);
    /* vaddph %zmm2, %zmm1, %zmm0, spelled out for assemblers without FP16. */
    __asm__ volatile("vpxord %%zmm1, %%zmm1, %%zmm1\n\t"
                     "vpxord %%zmm2, %%zmm2, %%zmm2\n\t"
                     ".byte 0x62, 0xf5, 0x74, 0x48, 0x58, 0xc2\n\t"
                     "vzeroupper"
                     :
                     :
                     : "xmm0", "xmm1", "xmm2");
    puts("PASS");
    return 0;
}
