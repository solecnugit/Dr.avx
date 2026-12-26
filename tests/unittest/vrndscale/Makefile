CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vrndscale_avx512: vrndscale_avx512.c vrndscale_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vrndscale_avx512
