CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vrcp14_avx512: vrcp14_avx512.c vrcp14_func.s
	$(CC) $(CFLAGS) $^ -lm -o $@

clean:
	rm -f vrcp14_avx512
