# Makefile for vmovdqu64 mask unittest

CC = gcc
AS = as
CFLAGS = -mavx512f -O2 -Wall
ASFLAGS = -64

TARGET = vmovdqu64_test
C_SOURCE = vmovdqu64_avx512.c
ASM_SOURCES = vmovdqu64_func.s vmovdqu64_emu.s
OBJ_FILES = vmovdqu64_func.o vmovdqu64_emu.o

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(C_SOURCE) $(OBJ_FILES)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.s
	$(AS) $(ASFLAGS) -o $@ $<

run: $(TARGET)
	./$(TARGET)

test: run

clean:
	rm -f $(TARGET) $(OBJ_FILES)

help:
	@echo "Available targets:"
	@echo "  all    - Build the test executable"
	@echo "  run    - Build and run the test"
	@echo "  test   - Alias for run"
	@echo "  clean  - Remove generated files"
	@echo "  help   - Show this help message"
