CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx -fno-tree-vectorize -pthread

all: reset_hold_avx512

reset_hold_avx512: reset_hold_avx512.c
	$(CC) $(CFLAGS) $^ -o $@ -lrt

clean:
	rm -f reset_hold_avx512
