CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx -fno-tree-vectorize

all: signal_xstate_avx512

signal_xstate_avx512: signal_xstate.c signal_xstate_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f signal_xstate_avx512
