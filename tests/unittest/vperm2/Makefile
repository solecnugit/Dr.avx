CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vperm2_avx512: vperm2_avx512.c vperm2_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vperm2_avx512
