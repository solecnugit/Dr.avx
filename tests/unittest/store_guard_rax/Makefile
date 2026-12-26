CC = gcc
CFLAGS = -O0 -g -Wall -Werror

store_guard_rax_avx512: store_guard_rax_avx512.c store_guard_rax_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f store_guard_rax_avx512
