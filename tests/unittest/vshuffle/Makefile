CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw

vshuffle_avx512: vshuffle_avx512.c vshuffle_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vshuffle_avx512
