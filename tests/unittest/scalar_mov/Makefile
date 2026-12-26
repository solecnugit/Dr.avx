CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw

scalar_mov_avx512: scalar_mov_avx512.c scalar_mov_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f scalar_mov_avx512
