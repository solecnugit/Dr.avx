CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vbroadcast_avx512: vbroadcast_avx512.c vbroadcast_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vbroadcast_avx512
