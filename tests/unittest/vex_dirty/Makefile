CC = gcc
# Plain C, so the compiler writes no vector register the test does not.
PLAIN = -O1 -g -Wall -Werror -mno-avx -fno-tree-vectorize -pthread

all: dirty_ibl dirty_relink dirty_abort dirty_end dirty_fault dirty_two dirty_fallback dirty_flush dirty_hi16

dirty_ibl: dirty_ibl.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_relink: dirty_relink.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_abort: dirty_abort.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_end: dirty_end.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_fault: dirty_fault.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_two: dirty_two.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_fallback: dirty_fallback.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_flush: dirty_flush.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

dirty_hi16: dirty_hi16.c dirty_func.s
	$(CC) $(PLAIN) $^ -o $@

clean:
	rm -f dirty_ibl dirty_relink dirty_abort dirty_end dirty_fault dirty_two dirty_fallback dirty_flush dirty_hi16
