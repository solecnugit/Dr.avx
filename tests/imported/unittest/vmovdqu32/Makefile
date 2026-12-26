# Makefile for vmovdqu32 test

CC = gcc
AS = as
CFLAGS = -mavx512f -Wall -O2
TARGET = vmovdqu32_test
OBJECTS = vmovdqu32_func.o vmovdqu32_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

vmovdqu32_avx512.o: vmovdqu32_avx512.c
	$(CC) -c $< $(CFLAGS)

vmovdqu32_func.o: vmovdqu32_func.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean
