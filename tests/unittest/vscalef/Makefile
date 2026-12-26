CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

vscalef_avx512: vscalef_avx512.c vscalef_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vscalef_avx512
