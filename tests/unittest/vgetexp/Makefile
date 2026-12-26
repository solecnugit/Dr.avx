CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vgetexp_avx512: vgetexp_avx512.c vgetexp_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vgetexp_avx512
