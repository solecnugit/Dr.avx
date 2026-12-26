#include <stdint.h>
#include <stdio.h>

extern void qwords(const uint64_t *, uint64_t (*)[8], unsigned, const uint64_t *, uintptr_t *);

int main(void)
{
    uint64_t a[16], out[16][8], *b = a + 8;
    uintptr_t saved[2];
    for (int i = 0; i < 16; ++i)
        a[i] = UINT64_C(0x9e3779b97f4a7c15) * (i + 1);
    for (unsigned mask = 0; mask < 256; ++mask) {
        qwords(a, out, mask | 0xff00, mask ? b : NULL, saved);
        if (saved[0] != (uintptr_t)a || saved[1] != (uintptr_t)a) {
            printf("red zone corrupted: vpmullq=%d vpandq=%d\n",
                   saved[0] != (uintptr_t)a, saved[1] != (uintptr_t)a);
            return 1;
        }
        for (int i = 0; i < 8; ++i) {
            uint64_t product = i < 4 ? a[i] * b[i] : 0;
            if (out[0][i] != product || out[1][i] != (product & b[i]))
                return 1;
            for (int op = 0; op < 2; ++op) {
                for (int row = 0; row < 7; ++row) {
                    uint64_t rhs = b[row == 6 ? 0 : i];
                    uint64_t value = op ? a[i] & rhs : a[i] * rhs;
                    int vl = row == 6 ? 8 : 2 << (row / 2);
                    uint64_t expected = i >= vl ? 0 : mask & (1U << i) ? value : row % 2 ? 0 : a[i];
                    if (out[2 + 7 * op + row][i] != expected) {
                        printf("mask %x op %d row %d lane %d\n", mask, op, row, i);
                        return 1;
                    }
                }
            }
        }
    }
    puts("PASS");
    return 0;
}
