# Makefile for kxnorb test

CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -Wall -O2
TARGET = kxnorb_avx512
OBJECTS = kxnorb.o kxnorb_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

kxnorb_avx512.o: kxnorb_avx512.c
	$(CC) -c $< $(CFLAGS)

kxnorb.o: kxnorb.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test
