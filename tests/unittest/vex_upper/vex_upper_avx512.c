#include <inttypes.h>
#include <stdio.h>

extern int upper(const void *, void *);
extern void trace_group(const void *, void *, int);
extern int long_block(const void *, void *, uint64_t);
extern void narrow_forms(const void *, void *);

int main(void)
{
    const uint64_t data[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    const unsigned keep[] = { 0, 4, 8, 8, 0, 4, 2, 2, 8, 0, 0, 8, 4, 4, 0, 2, 4, 2, 8, 4,
                              8, 4, 8, 8, 4, 8, 4, 8, 2, 1, 4, 2 };
    enum { count = sizeof(keep) / sizeof(keep[0]) };
    uint64_t out[count + 1][8];
    int failed = upper(data, out);
    if (failed)
        puts("grouped ZMM reads changed flags or RAX");
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < 8; ++j) {
            uint64_t want = j < keep[i] ? data[j] : 0;
            if (out[i][j] != want) {
                printf("case %d lane %d: %" PRIu64 " != %" PRIu64 "\n", i, j, out[i][j], want);
                failed = 1;
            }
        }
    }
    /* The VEX-only block clears indices 4..7, so they all select data[0]. */
    for (int i = 0; i < 8; ++i) {
        if (out[count][i] != data[i < 4 ? i : 0]) {
            printf("VSIB index lane %d selected %" PRIu64 "\n", i, out[count][i]);
            failed = 1;
        }
    }
    /* Exercise each branch to the shared resolution path after tracing. */
    for (int i = 0; i < 1024; ++i) {
        int which = i % 5;
        trace_group(data, out, which);
        for (int reg = 0; reg < 4; ++reg) {
            for (int j = 0; j < 8; ++j) {
                if (out[reg][j] != (reg == which && j >= 4 ? 0 : data[j])) {
                    printf("trace case %d: zmm%d lane %d changed\n", which, 4 * reg, j);
                    return 1;
                }
            }
        }
    }
    /* A VEX clear must survive a block split among large masked loads. */
    for (int i = 0; i < 16; ++i) {
        if (long_block(data, out, UINT64_C(0xf75c2b8441a07001) >> i) != 48)
            return 1;
        for (int j = 0; j < 8; ++j) {
            if (out[0][j] != (j < 4 ? data[j] : 0))
                return 1;
        }
    }
    /* Qwords of zmm2 each narrow form writes, in narrow_forms order. */
    static const unsigned width[] = { 4, 4, 4, 2, 4, 4, 2, 2, 1, 4, 2, 4, 2, 2, 4, 2, 2, 4, 4, 4, 2 };
    enum { forms = sizeof(width) / sizeof(width[0]) };
    static uint64_t regs[forms][3][8];
    narrow_forms(data, regs);
    for (int i = 0; i < forms; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (j >= width[i] && regs[i][0][j] != 0) {
                printf("narrow form %d: destination lane %d not cleared\n", i, j);
                failed = 1;
            }
            for (int s = 1; s < 3; ++s) {
                if (regs[i][s][j] != data[j]) {
                    printf("narrow form %d: source %d lane %d changed\n", i, s, j);
                    failed = 1;
                }
            }
        }
    }
    return failed;
}
