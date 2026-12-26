# Makefile for knotq test

CC = gcc
AS = as
CFLAGS = -mavx512f -Wall -O2
TARGET = knotq_avx512
OBJECTS = knotq_func.o knotq_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

knotq_avx512.o: knotq_avx512.c
	$(CC) -c $< $(CFLAGS)

knotq_func.o: knotq_func.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test
