#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Assembly function declarations
void vpsrlq_func(uint64_t *src, uint64_t *dest);   // Hardware AVX-512 implementation
void vpsrlq_emu(uint64_t *src, uint64_t *dest);    // Scalar emulation implementation

// C reference implementation: dest[i] = src[i] >> 7 for i = 0..3
static void vpsrlq_ref(uint64_t *src, uint64_t *dest) {
    for (int i = 0; i < 4; ++i) {
        dest[i] = src[i] >> 7;
    }
}

// Helper to print four quad-words of a destination array
static void print_dest(const char *name, uint64_t *dest) {
    printf("%s dest = { ", name);
    for (int i = 0; i < 4; ++i) {
        printf("0x%016llX%s", dest[i], i == 3 ? " }\n" : ", ");
    }
}

// Compare dest arrays element-wise; return 1 on full match
static int compare_dest(const char *test_name, uint64_t *dest1, uint64_t *dest2,
                        const char *name1, const char *name2) {
    int passed = 1;
    for (int i = 0; i < 4; ++i) {
        if (dest1[i] != dest2[i]) {
            passed = 0;
            break;
        }
    }

    printf("%s (%s vs %s): %s\n", test_name, name1, name2, passed ? "PASSED ✓" : "FAILED ✗");
    if (!passed) {
        for (int i = 0; i < 4; ++i) {
            printf("  idx %d: %s=0x%016llX, %s=0x%016llX\n", i, name1, dest1[i], name2, dest2[i]);
        }
    }
    printf("\n");
    return passed;
}

int main() {
    srand(1);

    printf("=== VPSRLQ AVX-512 INSTRUCTION TEST ===\n");
    printf("Testing Hardware vs Emulation vs Reference\n\n");

    uint64_t src[4];
    uint64_t dest_hw[4];
    uint64_t dest_emu[4];
    uint64_t dest_ref[4];

    // ------------------ Basic deterministic test ------------------
    src[0] = 0x0123456789ABCDEFULL;
    src[1] = 0xFEDCBA9876543210ULL;
    src[2] = 0x0F0E0D0C0B0A0908ULL;
    src[3] = 0xFFEEDDCCBBAA9988ULL;

    memset(dest_hw,  0, sizeof(dest_hw));
    memset(dest_emu, 0, sizeof(dest_emu));
    memset(dest_ref, 0, sizeof(dest_ref));

    vpsrlq_func(src, dest_hw);
    vpsrlq_emu(src, dest_emu);
    vpsrlq_ref(src, dest_ref);

    printf("--- Basic Shift Test ---\n");
    print_dest("Hardware",  dest_hw);
    print_dest("Emulation", dest_emu);
    print_dest("Reference", dest_ref);

    int basic_hw_vs_ref = compare_dest("Hardware vs Reference", dest_hw, dest_ref, "HW", "REF");
    int basic_emu_vs_ref = compare_dest("Emulation vs Reference", dest_emu, dest_ref, "EMU", "REF");
    int basic_hw_vs_emu = compare_dest("Hardware vs Emulation", dest_hw, dest_emu, "HW", "EMU");

    int basic_test_passed = basic_hw_vs_ref && basic_emu_vs_ref && basic_hw_vs_emu;

    // ------------------ Random test ------------------
    for (int i = 0; i < 4; ++i) {
        src[i] = ((uint64_t)rand() << 32) | rand();
    }

    memset(dest_hw,  0, sizeof(dest_hw));
    memset(dest_emu, 0, sizeof(dest_emu));
    memset(dest_ref, 0, sizeof(dest_ref));

    vpsrlq_func(src, dest_hw);
    vpsrlq_emu(src, dest_emu);
    vpsrlq_ref(src, dest_ref);

    printf("--- Random Shift Test ---\n");
    print_dest("Source", src);
    print_dest("Hardware",  dest_hw);
    print_dest("Emulation", dest_emu);
    print_dest("Reference", dest_ref);

    int rand_hw_vs_ref = compare_dest("Hardware vs Reference", dest_hw, dest_ref, "HW", "REF");
    int rand_emu_vs_ref = compare_dest("Emulation vs Reference", dest_emu, dest_ref, "EMU", "REF");
    int rand_hw_vs_emu = compare_dest("Hardware vs Emulation", dest_hw, dest_emu, "HW", "EMU");

    int random_test_passed = rand_hw_vs_ref && rand_emu_vs_ref && rand_hw_vs_emu;
    int all_tests_passed   = basic_test_passed && random_test_passed;

    printf("=== OVERALL RESULT ===\n");
    printf("Basic test: %s\n",  basic_test_passed   ? "PASSED ✓" : "FAILED ✗");
    printf("Random test: %s\n", random_test_passed ? "PASSED ✓" : "FAILED ✗");
    printf("All tests: %s\n",   all_tests_passed    ? "PASSED ✓" : "FAILED ✗");

    if (all_tests_passed) {
        printf("\n🎉 All implementations are working correctly!\n");
    }

    return all_tests_passed ? 0 : 1;
}
