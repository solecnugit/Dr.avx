#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

extern void convert(const void *, void *, void *, unsigned);

int main(void)
{
    int page = sysconf(_SC_PAGESIZE);
    unsigned char *mem = mmap(NULL, page * 2, PROT_READ | PROT_WRITE,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED || mprotect(mem + page, page, PROT_NONE))
        return 1;
    const uint32_t data[] = { 0, 0x80000000, 1, 0x80000001, 0x3f812345, 0xbf812345,
                              0x7fc00000, 0xff800123, 0x7f800000, 0xff800000,
                              0x7f7fffff, 0x477fe000, 0x35800001, 0x33800000,
                              0x33000000, 0x00800000 };
    const unsigned masks[] = { 0, 0xffff, 0xf0f0, 0x5183, 0x8000 };
    uint32_t out[128];
    for (int m = 0; m < 5; ++m) {
        for (int r = 0; r < 4; ++r) {
            memset(out, 0x55, sizeof(out));
            memcpy(mem + page - 8, data + 4, 8);
            _mm_setcsr(0x1f80 | (r << 13));
            convert(data, mem + page - 8, out, masks[m]);
            printf("%x/%d csr=%x\n", masks[m], r, _mm_getcsr());
            for (int j = 0; j < 128; ++j)
                printf("%08x%c", out[j], (j & 15) == 15 ? '\n' : ' ');
        }
    }
    _mm_setcsr(0x1f80);
    munmap(mem, 2 * page);
    return 0;
}
