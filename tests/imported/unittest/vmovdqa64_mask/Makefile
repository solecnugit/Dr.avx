# Makefile for vmovdqa64 test

CC = gcc
AS = as
CFLAGS = -mavx512f -Wall -O2
TARGET = vmovdqa64_test
OBJECTS = vmovdqa64_func.o vmovdqa64_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

vmovdqa64_avx512.o: vmovdqa64_avx512.c
	$(CC) -c $< $(CFLAGS)

vmovdqa64_func.o: vmovdqa64_func.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean 