CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vcvtph_avx512: vcvtph_avx512.c vcvtph_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vcvtph_avx512
