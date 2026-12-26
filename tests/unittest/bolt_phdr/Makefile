LLVM_BOLT ?= llvm-bolt

bolt_phdr: bolt_phdr.c
	$(CC) -O2 -Wall -Werror -fPIE -pie -Wl,--emit-relocs $< -o $@.orig
	$(LLVM_BOLT) $@.orig --no-huge-pages -o $@
	$(RM) $@.orig

.PHONY: clean
clean:
	$(RM) bolt_phdr bolt_phdr.orig
