CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -g
ASFLAGS = -64

TARGET = vpgatherdd_test
C_SOURCE = vpgatherdd_avx512.c
ASM_SOURCE = vpgatherdd_func.s
ASM_OBJECT = vpgatherdd_func.o

all: $(TARGET)

$(ASM_OBJECT): $(ASM_SOURCE)
	$(AS) $(ASFLAGS) -o $(ASM_OBJECT) $(ASM_SOURCE)

$(TARGET): $(C_SOURCE) $(ASM_OBJECT)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ASM_OBJECT)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ASM_OBJECT)

.PHONY: all run clean 