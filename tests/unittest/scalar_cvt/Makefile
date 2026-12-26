CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw

scalar_cvt_avx512: scalar_cvt_avx512.c scalar_cvt_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f scalar_cvt_avx512
