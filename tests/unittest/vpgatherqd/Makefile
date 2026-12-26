CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw

vpgatherqd_avx512: vpgatherqd_avx512.c vpgatherqd_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpgatherqd_avx512
