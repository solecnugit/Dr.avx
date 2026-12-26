CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw -mavx512vl

vsadpack_avx512: vsadpack_avx512.c vsadpack_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vsadpack_avx512
