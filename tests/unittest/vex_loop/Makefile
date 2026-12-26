CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw -mavx512vl

vex_loop_avx512: vex_loop_avx512.c vex_loop_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vex_loop_avx512
