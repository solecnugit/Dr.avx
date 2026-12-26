/* A dirty thread's own blocks must go when their code does. A dirty thread
 * calls code on a page it then unmaps; new code mapped at the same address
 * must run, not the block built from the old code. Plain C, so the compiler
 * writes no vector register the test does not. */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void zset(const uint8_t *src);
extern void zget(uint8_t *out);

static uint8_t src[64] __attribute__((aligned(64)));

/* mov $imm, %eax; vaddps %ymm2, %ymm2, %ymm1; ret */
static void
emit(uint8_t *p, int imm)
{
    static const uint8_t tail[] = { 0xc5, 0xec, 0x58, 0xca, 0xc3 };
    p[0] = 0xb8;
    memcpy(p + 1, &imm, 4);
    memcpy(p + 5, tail, sizeof(tail));
}

int
main(void)
{
    long page = sysconf(_SC_PAGESIZE);
    for (int i = 0; i < 64; ++i)
        src[i] = (uint8_t)(0x41 + i);
    uint8_t *code = mmap(NULL, page, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (code == MAP_FAILED)
        return 1;
    int bad = 0;
    uint8_t out[64];
    for (int v = 1; v <= 20; ++v) {
        emit(code, v);
        int got = 0;
        for (int i = 0; i < 3; ++i) {
            zset(src);
            got = ((int (*)(void))code)();
            zget(out);
            for (int j = 32; j < 64; ++j)
                bad += out[j] != 0;
            bad += got != v;
        }
        munmap(code, page);
        if (mmap(code, page, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != code)
            return 1;
    }
    printf("code replaced while dirty: %s\n", bad == 0 ? "new code runs" : "FAIL: old code ran");
    return bad != 0;
}
