# Makefile for knotw test

CC = gcc
AS = as
CFLAGS = -mavx512f -Wall -O2
TARGET = knotw_avx512
OBJECTS = knotw_func.o knotw_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

knotw_avx512.o: knotw_avx512.c
	$(CC) -c $< $(CFLAGS)

knotw_func.o: knotw_func.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test
