# Makefile for knotb test

CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -Wall -O2
TARGET = knotb_avx512
OBJECTS = knotb_func.o knotb_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

knotb_avx512.o: knotb_avx512.c
	$(CC) -c $< $(CFLAGS)

knotb_func.o: knotb_func.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test
