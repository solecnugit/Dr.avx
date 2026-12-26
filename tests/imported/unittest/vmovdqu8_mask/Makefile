# Makefile for vmovdqu8 test

CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -Wall -O2
TARGET = vmovdqu8_test
OBJECTS = vmovdqu8_func.o vmovdqu8_emu.o vmovdqu8_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

vmovdqu8_avx512.o: vmovdqu8_avx512.c
	$(CC) -c $< $(CFLAGS)

vmovdqu8_func.o: vmovdqu8_func.s
	$(AS) -64 -o $@ $<

vmovdqu8_emu.o: vmovdqu8_emu.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean
