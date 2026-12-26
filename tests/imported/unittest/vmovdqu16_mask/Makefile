CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -g
ASFLAGS = -64

TARGET = vmovdqu16_test
C_SOURCE = vmovdqu_avx512.c
ASM_SOURCES = vmovdqu_func.s vmovdqu_emu.s
ASM_OBJECTS = vmovdqu_func.o vmovdqu_emu.o

all: $(TARGET)

vmovdqu_func.o: vmovdqu_func.s
	$(AS) $(ASFLAGS) -o vmovdqu_func.o vmovdqu_func.s

vmovdqu_emu.o: vmovdqu_emu.s
	$(AS) $(ASFLAGS) -o vmovdqu_emu.o vmovdqu_emu.s

$(TARGET): $(C_SOURCE) $(ASM_OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ASM_OBJECTS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ASM_OBJECTS)

.PHONY: all run clean 