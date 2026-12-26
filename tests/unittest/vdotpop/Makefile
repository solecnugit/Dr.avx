CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512vnni -mavx512vpopcntdq

vdotpop_avx512: vdotpop_avx512.c vdotpop_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vdotpop_avx512
