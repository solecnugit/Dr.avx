CC = gcc
# The oracle must not contain AVX-512, so dravx never rewrites it.
REFFLAGS = -O2 -Wall -Werror -mno-avx512f
CFLAGS = -O2 -Wall -Werror -mavx512f

rcp14_exact_avx512: rcp14_exact_avx512.c rcp14_ref.c rcp14_exact.h
	$(CC) $(REFFLAGS) -c rcp14_ref.c -o rcp14_ref.o
	$(CC) $(CFLAGS) rcp14_exact_avx512.c rcp14_ref.o -o $@
	rm -f rcp14_ref.o

clean:
	rm -f rcp14_exact_avx512
