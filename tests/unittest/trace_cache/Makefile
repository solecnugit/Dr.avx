CC = gcc
CFLAGS = -O0 -g -Wall -Werror

trace_cache: trace_cache.c trace_cache_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f trace_cache
