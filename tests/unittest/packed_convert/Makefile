CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

packed_convert_avx512: packed_convert_avx512.c packed_convert_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f packed_convert_avx512
