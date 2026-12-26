CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f

vucomis_avx512: vucomis_avx512.c vucomis_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vucomis_avx512
