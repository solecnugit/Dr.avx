CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw

align_avx512: align_avx512.c align_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f align_avx512
