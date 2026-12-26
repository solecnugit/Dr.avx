CC = gcc
CFLAGS = -O0 -g -Wall -Werror -mavx512f -mavx512vl

all: vex_lower_avx512 vex_lower_fault

vex_lower_avx512: vex_lower_avx512.c vex_lower.py
	python3 vex_lower.py | $(CC) $(CFLAGS) vex_lower_avx512.c -x assembler - -o $@

vex_lower_fault: vex_lower_fault.c vex_lower_fault_func.s
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f vex_lower_avx512 vex_lower_fault
