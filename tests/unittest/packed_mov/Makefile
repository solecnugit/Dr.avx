CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

packed_mov_avx512: packed_mov_avx512.c packed_mov_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f packed_mov_avx512
