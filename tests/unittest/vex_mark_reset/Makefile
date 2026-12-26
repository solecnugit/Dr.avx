CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx -fno-tree-vectorize -pthread

all: vex_mark_reset_avx512

vex_mark_reset_avx512: vex_mark_reset_avx512.c vex_mark_reset_func.s
	$(CC) $(CFLAGS) -Wl,-z,lazy $^ -o $@

clean:
	rm -f vex_mark_reset_avx512
