/* BOLT places PT_PHDR in a new load segment. Check that the application
 * receives that table through AT_PHDR and can locate its own entry point.
 */
#include <elf.h>
#include <stdio.h>
#include <sys/auxv.h>

int
main(void)
{
    const Elf64_Phdr *phdr = (const Elf64_Phdr *)getauxval(AT_PHDR);
    unsigned long count = getauxval(AT_PHNUM);
    unsigned long entry = getauxval(AT_ENTRY);
    const Elf64_Phdr *table = NULL, *first = NULL;
    if (phdr == NULL || getauxval(AT_PHENT) != sizeof(*phdr))
        return 1;
    for (unsigned long i = 0; i < count; ++i) {
        if (phdr[i].p_type == PT_PHDR)
            table = &phdr[i];
        if (phdr[i].p_type == PT_LOAD && first == NULL)
            first = &phdr[i];
    }
    if (first == NULL || table == NULL || table->p_offset < first->p_filesz ||
        table->p_filesz != count * sizeof(*phdr))
        return 1;
    unsigned long bias = (unsigned long)phdr - table->p_vaddr;
    for (unsigned long i = 0; i < count; ++i) {
        unsigned long start = bias + phdr[i].p_vaddr;
        if (phdr[i].p_type == PT_LOAD && (phdr[i].p_flags & PF_X) &&
            entry >= start && entry - start < phdr[i].p_memsz) {
            puts("Relocated ELF program headers: PASS");
            return 0;
        }
    }
    return 1;
}
