#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Assembly function declarations
void vextracti64x2_func(uint64_t *src, uint64_t *dest_base);   // Hardware AVX512 implementation
void vextracti64x2_emu(uint64_t *src, uint64_t *dest_base);    // Scalar emulation implementation

// C reference implementation: extract upper 128-bit lane (elements 2 & 3) from the 256-bit vector
static void vextracti64x2_ref(uint64_t *src, uint64_t *dest_base) {
    dest_base[0] = src[2];
    dest_base[1] = src[3];
}

// Helper to print destination elements
static void print_dest(const char *name, uint64_t *dest) {
    printf("%s dest = [0x%016llX, 0x%016llX]\n", name, dest[0], dest[1]);
}

// Compare two dest buffers (2×64-bit)
static int compare_dest(const char *test_name, uint64_t *dest1, uint64_t *dest2,
                        const char *name1, const char *name2) {
    int passed = (dest1[0] == dest2[0]) && (dest1[1] == dest2[1]);
    printf("%s (%s vs %s): %s\n", test_name, name1, name2, passed ? "PASSED \u2713" : "FAILED \u2717");
    if (!passed) {
        printf("  %s=[0x%016llX, 0x%016llX], %s=[0x%016llX, 0x%016llX]\n",
               name1, dest1[0], dest1[1], name2, dest2[0], dest2[1]);
    }
    printf("\n");
    return passed;
}

int main() {
    srand(1);

    printf("=== VEXTRACTI64X2 AVX512 INSTRUCTION TEST ===\n");
    printf("Testing Hardware vs Emulation vs Reference\n\n");

    uint64_t src[4];         // 256-bit source (4×64-bit)
    uint64_t dest_hw[2];
    uint64_t dest_emu[2];
    uint64_t dest_ref[2];

    // ------------------ Basic deterministic test ------------------
    src[0] = 0x0123456789ABCDEFULL;
    src[1] = 0xFEDCBA9876543210ULL;
    src[2] = 0x0F0E0D0C0B0A0908ULL;
    src[3] = 0x8877665544332211ULL;

    memset(dest_hw,  0, sizeof(dest_hw));
    memset(dest_emu, 0, sizeof(dest_emu));
    memset(dest_ref, 0, sizeof(dest_ref));

    vextracti64x2_func(src, dest_hw);
    vextracti64x2_emu(src, dest_emu);
    vextracti64x2_ref(src, dest_ref);

    printf("--- Basic Extract Test ---\n");
    print_dest("Hardware",  dest_hw);
    print_dest("Emulation", dest_emu);
    print_dest("Reference", dest_ref);

    int basic_hw_vs_ref = compare_dest("Hardware vs Reference", dest_hw, dest_ref, "HW", "REF");
    int basic_emu_vs_ref = compare_dest("Emulation vs Reference", dest_emu, dest_ref, "EMU", "REF");
    int basic_hw_vs_emu = compare_dest("Hardware vs Emulation", dest_hw, dest_emu, "HW", "EMU");

    int basic_test_passed = basic_hw_vs_ref && basic_emu_vs_ref && basic_hw_vs_emu;

    // ------------------ Random test ------------------
    src[0] = ((uint64_t)rand() << 32) | rand();
    src[1] = ((uint64_t)rand() << 32) | rand();
    src[2] = ((uint64_t)rand() << 32) | rand();
    src[3] = ((uint64_t)rand() << 32) | rand();

    memset(dest_hw,  0, sizeof(dest_hw));
    memset(dest_emu, 0, sizeof(dest_emu));
    memset(dest_ref, 0, sizeof(dest_ref));

    vextracti64x2_func(src, dest_hw);
    vextracti64x2_emu(src, dest_emu);
    vextracti64x2_ref(src, dest_ref);

    printf("--- Random Extract Test ---\n");
    printf("Source = [0x%016llX, 0x%016llX, 0x%016llX, 0x%016llX]\n", src[0], src[1], src[2], src[3]);
    print_dest("Hardware",  dest_hw);
    print_dest("Emulation", dest_emu);
    print_dest("Reference", dest_ref);

    int rand_hw_vs_ref = compare_dest("Hardware vs Reference", dest_hw, dest_ref, "HW", "REF");
    int rand_emu_vs_ref = compare_dest("Emulation vs Reference", dest_emu, dest_ref, "EMU", "REF");
    int rand_hw_vs_emu = compare_dest("Hardware vs Emulation", dest_hw, dest_emu, "HW", "EMU");

    int random_test_passed = rand_hw_vs_ref && rand_emu_vs_ref && rand_hw_vs_emu;
    int all_tests_passed   = basic_test_passed && random_test_passed;

    printf("=== OVERALL RESULT ===\n");
    printf("Basic test: %s\n",  basic_test_passed   ? "PASSED \u2713" : "FAILED \u2717");
    printf("Random test: %s\n", random_test_passed ? "PASSED \u2713" : "FAILED \u2717");
    printf("All tests: %s\n",   all_tests_passed    ? "PASSED \u2713" : "FAILED \u2717");

    if (all_tests_passed) {
        printf("\n\xF0\x9F\x8E\x89 All implementations are working correctly!\n");
    }

    return all_tests_passed ? 0 : 1;
}
