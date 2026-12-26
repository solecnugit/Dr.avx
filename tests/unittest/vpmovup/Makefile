CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512bw

all: vpmovsx_avx512 vpmovzx_avx512

vpmovsx_avx512: vpmovup_avx512.c vpmovup_func.s
	$(CC) $(CFLAGS) -Wa,--defsym,signed_input=1 $^ -o $@

vpmovzx_avx512: vpmovup_avx512.c vpmovup_func.s
	$(CC) $(CFLAGS) -Wa,--defsym,signed_input=0 $^ -o $@

clean:
	rm -f vpmovsx_avx512 vpmovzx_avx512
