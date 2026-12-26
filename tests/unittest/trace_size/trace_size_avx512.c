/* Hot loops whose traces come close to the 64 KB fragment limit. Under
 * -store_translations a trace is rewritten again from its blocks' app code
 * and can grow past the limit after the size check passed; DR must then
 * give up on the trace instead of stopping the program. Each loop's result
 * must match native.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define LOOPS(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13)
#define DECL(n) void loop_##n(uint8_t *buf);
LOOPS(DECL)
#define ROW(n) loop_##n,
static void (*const loops[])(uint8_t *) = { LOOPS(ROW) };

int
main(void)
{
    static uint8_t buf[128] __attribute__((aligned(64)));
    for (int n = 0; n < (int)(sizeof(loops) / sizeof(loops[0])); n++) {
        memset(buf, 0, sizeof(buf));
        loops[n](buf);
        uint64_t h = 1469598103934665603ULL;
        for (int i = 0; i < (int)sizeof(buf); i++)
            h = (h ^ buf[i]) * 1099511628211ULL;
        printf("loop %d: %016llx\n", n, (unsigned long long)h);
    }
    return 0;
}
