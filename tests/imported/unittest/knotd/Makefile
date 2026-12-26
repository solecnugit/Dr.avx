# Makefile for knotd test

CC = gcc
AS = as
CFLAGS = -mavx512f -Wall -O2
TARGET = knotd_avx512
OBJECTS = knotd_func.o knotd_avx512.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(CFLAGS)

knotd_avx512.o: knotd_avx512.c
	$(CC) -c $< $(CFLAGS)

knotd_func.o: knotd_func.s
	$(AS) -64 -o $@ $<

clean:
	rm -f $(TARGET) $(OBJECTS)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test
