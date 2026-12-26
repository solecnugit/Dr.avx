CC = gcc
CFLAGS = -O0 -g -Wall -Werror

trace_flags: trace_flags.c trace_flags_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f trace_flags
