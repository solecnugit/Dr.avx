CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vmovnt_avx512: vmovnt_avx512.c vmovnt_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vmovnt_avx512
