vpmaddwd_disp8_avx512: vpmaddwd_disp8_avx512.c vpmaddwd_disp8_func.s
	$(CC) -O0 -g -Wall -Werror -mavx512f -mavx512bw $^ -o $@

clean:
	rm -f vpmaddwd_disp8_avx512
