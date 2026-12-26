CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw -mavx512dq -mavx512vl

spec_forms_avx512: spec_forms_avx512.c spec_forms_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f spec_forms_avx512
