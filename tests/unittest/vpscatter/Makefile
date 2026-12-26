CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vpscatter_avx512: vpscatter_avx512.c vpscatter_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpscatter_avx512
