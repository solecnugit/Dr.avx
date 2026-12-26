CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx

all: xrstor_trace_avx512

xrstor_trace_avx512: xrstor_trace.c xrstor_trace_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f xrstor_trace_avx512
