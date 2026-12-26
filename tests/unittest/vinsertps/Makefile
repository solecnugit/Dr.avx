CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw -mavx512dq

vinsertps_avx512: vinsertps_avx512.c vinsertps_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vinsertps_avx512
