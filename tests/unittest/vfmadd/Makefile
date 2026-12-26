CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vfmadd_avx512: vfmadd_avx512.c vfmadd_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vfmadd_avx512
