CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512dq -mavx512vl

vreduce_avx512: vreduce_avx512.c vreduce_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vreduce_avx512
