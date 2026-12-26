CC = gcc
CFLAGS = -O1 -g -Wall -Werror -mno-avx

all: fault_flags_avx512

fault_flags_avx512: fault_flags.c fault_flags_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f fault_flags_avx512
