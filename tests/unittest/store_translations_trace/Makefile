store_translations_trace_avx512: store_translations_trace_avx512.c store_translations_trace_func.s
	$(CC) -O0 -g -Wall -Werror -mavx512f -mavx512bw $^ -o $@

clean:
	rm -f store_translations_trace_avx512
