CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

scalar_fp_avx512: scalar_fp_avx512.c scalar_fp_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f scalar_fp_avx512
