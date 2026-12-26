CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw -mavx512dq -mavx512vl

vinteger_avx512: vinteger_avx512.c vinteger_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vinteger_avx512
