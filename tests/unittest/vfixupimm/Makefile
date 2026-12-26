CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vfixupimm_avx512: vfixupimm_avx512.c vfixupimm_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vfixupimm_avx512
