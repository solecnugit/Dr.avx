CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512bw -mavx512vl

# Keep the code cache out of RIP-relative range of rewriter constants.
vpermt2w_avx512: vpermt2w_avx512.c vpermt2w_func.s Makefile
	$(CC) $(CFLAGS) -no-pie $(filter %.c %.s,$^) -o $@

clean:
	rm -f vpermt2w_avx512
