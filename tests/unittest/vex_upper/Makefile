CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

all: vex_upper_avx512 mixed_avx512

vex_upper_avx512: vex_upper_avx512.c vex_upper_func.s
	$(CC) $(CFLAGS) $^ -o $@

mixed_avx512: mixed.c mixed.py
	python3 mixed.py | $(CC) $(CFLAGS) mixed.c -x assembler - -o $@

clean:
	rm -f vex_upper_avx512 mixed_avx512
