CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw -mavx512vl

vshift_avx512: vshift_avx512.c vshift_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vshift_avx512
