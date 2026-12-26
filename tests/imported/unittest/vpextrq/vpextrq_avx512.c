#include <immintrin.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Assembly functions declarations
void vpextrq_func(uint64_t *src, uint64_t *dest_base);   // Hardware AVX512 implementation
void vpextrq_emu(uint64_t *src, uint64_t *dest_base);    // Scalar emulation implementation

// C reference implementation: extract src[1] into dest[8]
static void vpextrq_ref(uint64_t *src, uint64_t *dest_base) {
    dest_base[8] = src[1];
}

// Helper to print destination element at index 8
static void print_dest(const char *name, uint64_t *dest) {
    printf("%s dest[8] = 0x%016llX (%llu)\n", name, dest[8], dest[8]);
}

// Compare dest[8] between two arrays
static int compare_dest(const char *test_name, uint64_t *dest1, uint64_t *dest2,
                        const char *name1, const char *name2) {
    int passed = (dest1[8] == dest2[8]);
    printf("%s (%s vs %s): %s\n", test_name, name1, name2, passed ? "PASSED ✓" : "FAILED ✗");
    if (!passed) {
        printf("  %s=0x%016llX, %s=0x%016llX\n", name1, dest1[8], name2, dest2[8]);
    }
    printf("\n");
    return passed;
}

int main() {
    srand(1);

    printf("=== VPEXTRQ AVX512 INSTRUCTION TEST ===\n");
    printf("Testing Hardware vs Emulation vs Reference\n\n");

    uint64_t src[2];
    uint64_t dest_hw[9];   // Need at least 9 elements for offset 0x40 (8 * 8 bytes)
    uint64_t dest_emu[9];
    uint64_t dest_ref[9];

    // ------------------ Basic deterministic test ------------------
    src[0] = 0x0123456789ABCDEFULL;
    src[1] = 0xFEDCBA9876543210ULL;

    memset(dest_hw,  0, sizeof(dest_hw));
    memset(dest_emu, 0, sizeof(dest_emu));
    memset(dest_ref, 0, sizeof(dest_ref));

    vpextrq_func(src, dest_hw);
    vpextrq_emu(src, dest_emu);
    vpextrq_ref(src, dest_ref);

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

    memset(dest_hw,  0, sizeof(dest_hw));
    memset(dest_emu, 0, sizeof(dest_emu));
    memset(dest_ref, 0, sizeof(dest_ref));

    vpextrq_func(src, dest_hw);
    vpextrq_emu(src, dest_emu);
    vpextrq_ref(src, dest_ref);

    printf("--- Random Extract Test ---\n");
    printf("Source[0] = 0x%016llX, Source[1] = 0x%016llX\n", src[0], src[1]);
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
