CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw -mavx512vbmi -mavx512vbmi2

vbmi2_avx512: vbmi2_avx512.c vbmi2_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vbmi2_avx512
