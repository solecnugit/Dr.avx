/* Build with make. */
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

extern void kmask_func(uint64_t a, uint64_t b, uint64_t *out);

int
main(void)
{
    const uint64_t inputs[] = { 0, 1, 0x80000000, 0xfffe, 0x8000123456789abc, UINT64_MAX };
    int errors = 0;
    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        for (unsigned j = 0; j < sizeof(inputs) / sizeof(inputs[0]); j++) {
            uint64_t a = inputs[i], b = inputs[j];
            uint64_t expected[] = {
                65535, UINT64_MAX, (uint8_t)a, ((uint8_t)a << 8) | (uint8_t)b,
                1, UINT64_MAX, (uint32_t)(a | b) == 0, (uint32_t)(a | b) == UINT32_MAX,
                (uint16_t)(a & b) == 0, (uint16_t)(~a & b) == 0, 0, 0,
                (uint16_t)~(a ^ b), (uint8_t)~a, (uint32_t)(~a & b), (uint16_t)(a + b),
                (a << 32) | (uint32_t)b, (uint32_t)b,
            };
            uint64_t out[sizeof(expected) / sizeof(*expected)] = { 0 };
            kmask_func(a, b, out);
            for (unsigned k = 0; k < sizeof(out) / sizeof(*out); k++) {
                if (out[k] != expected[k]) {
                    printf("input %u,%u result %u: %lx expected %lx\n", i, j, k, out[k], expected[k]);
                    errors++;
                }
            }
        }
    }
    puts(errors ? "FAIL" : "PASS");
    return errors != 0;
}
