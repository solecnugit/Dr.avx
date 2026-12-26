CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512dq -mavx512vl

vrange_avx512: vrange_avx512.c vrange_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vrange_avx512
