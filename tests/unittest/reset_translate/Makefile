CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx -fno-tree-vectorize -pthread

all: reset_translate_avx512

reset_translate_avx512: reset_translate_avx512.c reset_translate_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f reset_translate_avx512
