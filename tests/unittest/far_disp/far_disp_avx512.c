#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

/* A part offset added to disp32 0x7ffffffa wraps to an address 4 GiB lower.
 * Map that alias too, so a wrong rewrite reads or writes it silently. */
#define DISP 0x7ffffffaUL
#define SLOTS 256
#define SIZE (SLOTS * 64)
#define GIB4 (1UL << 32)

extern void far_disp_func(uint8_t *far, uint8_t *near, uint8_t *far_out, uint8_t *near_out,
                          uint64_t k);

static uint8_t near_mem[SIZE + 64] __attribute__((aligned(64)));
static uint8_t far_out[SIZE], near_out[SIZE];

int
main(void)
{
    uint8_t *far = NULL, *alias = NULL;
    for (uintptr_t hint = 0x300000000UL; hint < 0x10000000000UL; hint += 0x100000000UL) {
        far = mmap((void *)hint, SIZE, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        alias = mmap((void *)(hint - GIB4), SIZE, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        if (far == (void *)hint && alias == (void *)(hint - GIB4))
            break;
        if (far != MAP_FAILED)
            munmap(far, SIZE);
        if (alias != MAP_FAILED)
            munmap(alias, SIZE);
        far = NULL;
    }
    if (far == NULL) {
        puts("FAIL: cannot map the test regions");
        return 1;
    }
    for (int i = 0; i < SIZE; ++i)
        far[i] = near_mem[64 + i] = (uint8_t)(i * 37 + 11);
    memset(alias, 0x22, SIZE);
    memset(far_out, 0x55, SIZE);
    memset(near_out, 0x55, SIZE);
    far_disp_func(far - DISP, near_mem + 64 - 0x40, far_out, near_out, 0xa5c3f00f96e1785aULL);

    int bad = 0;
    for (int s = 0; s < SLOTS; ++s) {
        if (memcmp(far_out + s * 64, near_out + s * 64, 64) != 0) {
            printf("FAIL: case %d register result differs\n", s);
            ++bad;
        }
        if (memcmp(far + s * 64, near_mem + 64 + s * 64, 64) != 0) {
            printf("FAIL: case %d memory differs\n", s);
            ++bad;
        }
    }
    for (int i = 0; i < SIZE; ++i) {
        if (alias[i] != 0x22) {
            printf("FAIL: write 4 GiB below the operand at slot %d\n", i / 64);
            ++bad;
            break;
        }
    }
    if (bad)
        return 1;
    puts("PASS");
    return 0;
}
