CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512ifma

vpmadd52_avx512: vpmadd52_avx512.c vpmadd52_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpmadd52_avx512
