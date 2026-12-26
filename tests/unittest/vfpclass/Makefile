CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512dq -mavx512vl

vfpclass_avx512: vfpclass_avx512.c vfpclass_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vfpclass_avx512
