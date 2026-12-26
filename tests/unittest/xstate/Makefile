CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx

all: xstate_avx512

xstate_avx512: xstate.c xstate_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f xstate_avx512
