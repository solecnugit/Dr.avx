CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512dq

vpmullq_avx512: vpmullq_avx512.c vpmullq_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpmullq_avx512
