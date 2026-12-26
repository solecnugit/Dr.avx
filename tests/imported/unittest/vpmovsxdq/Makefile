CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512dq -mavx512vl -g
ASFLAGS = -64

TARGET = vpmovsxdq_test
C_SOURCE = vpmovsxdq_avx512.c
ASM_SOURCES = vpmovsxdq_func.s vpmovsxdq_emu.s
ASM_OBJECTS = vpmovsxdq_func.o vpmovsxdq_emu.o

all: $(TARGET)

vpmovsxdq_func.o: vpmovsxdq_func.s
	$(AS) $(ASFLAGS) -o vpmovsxdq_func.o vpmovsxdq_func.s

vpmovsxdq_emu.o: vpmovsxdq_emu.s
	$(AS) $(ASFLAGS) -o vpmovsxdq_emu.o vpmovsxdq_emu.s

$(TARGET): $(C_SOURCE) $(ASM_OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ASM_OBJECTS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ASM_OBJECTS)

.PHONY: all run clean 


