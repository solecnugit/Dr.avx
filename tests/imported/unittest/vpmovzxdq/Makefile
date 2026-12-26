CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512dq -mavx512vl -g
ASFLAGS = -64

TARGET = vpmovzxdq_test
C_SOURCE = vpmovzxdq_avx512.c
ASM_SOURCES = vpmovzxdq_func.s vpmovzxdq_emu.s
ASM_OBJECTS = vpmovzxdq_func.o vpmovzxdq_emu.o

all: $(TARGET)

vpmovzxdq_func.o: vpmovzxdq_func.s
	$(AS) $(ASFLAGS) -o vpmovzxdq_func.o vpmovzxdq_func.s

vpmovzxdq_emu.o: vpmovzxdq_emu.s
	$(AS) $(ASFLAGS) -o vpmovzxdq_emu.o vpmovzxdq_emu.s

$(TARGET): $(C_SOURCE) $(ASM_OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ASM_OBJECTS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ASM_OBJECTS)

.PHONY: all run clean 