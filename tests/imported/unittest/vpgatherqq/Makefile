CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -g
ASFLAGS = -64

TARGET = vpgatherqq_test
C_SOURCE = vpgatherqq_avx512.c
ASM_SOURCE = vpgatherqq_func.s
ASM_OBJECT = vpgatherqq_func.o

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