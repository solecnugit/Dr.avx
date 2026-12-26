CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl -mavx512dq

vector_lane_avx512: vector_lane_avx512.c vector_lane_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vector_lane_avx512
