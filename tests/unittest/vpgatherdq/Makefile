CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl
DRAVX_DEBUG ?= ../../../build-loop-debug/bin64/dravx

vpgatherdq_avx512: vpgatherdq_avx512.c vpgatherdq_func.s
	$(CC) $(CFLAGS) $^ -o $@

.PHONY: check-debug clean
check-debug: vpgatherdq_avx512
	$(DRAVX_DEBUG) -quiet -debug -rw_verify 1 -- ./$<

clean:
	rm -f vpgatherdq_avx512
