CC = gcc
CFLAGS = -O0 -g -Wall -Werror

icl_ext_avx512: icl_ext_avx512.c icl_ext_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f icl_ext_avx512
