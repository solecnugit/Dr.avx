CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw

vpermb_avx512: vpermb_avx512.c vpermb_func.s
	$(CC) $(CFLAGS) -no-pie $^ -o $@

clean:
	rm -f vpermb_avx512
