CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vpaddq_avx512: vpaddq_avx512.c vpaddq_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpaddq_avx512
