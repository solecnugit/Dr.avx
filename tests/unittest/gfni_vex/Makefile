CC = gcc
CFLAGS = -O0 -g -Wall -Werror

gfni_vex_avx512: gfni_vex_avx512.c gfni_vex_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f gfni_vex_avx512
