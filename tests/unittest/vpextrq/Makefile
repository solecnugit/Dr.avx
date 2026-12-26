CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512dq

vpextrq_avx512: vpextrq_avx512.c vpextrq_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vpextrq_avx512
