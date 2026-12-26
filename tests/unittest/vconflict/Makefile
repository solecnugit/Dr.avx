CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512cd -mavx512vl

vconflict_avx512: vconflict_avx512.c vconflict_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vconflict_avx512
