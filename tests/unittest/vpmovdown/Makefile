CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw

vpmovdown_avx512: vpmovdown_avx512.c vpmovdown_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpmovdown_avx512
