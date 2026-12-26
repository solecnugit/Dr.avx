CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512dq -mavx512vl -g
ASFLAGS = -64

TARGET = vpmovsxwd_test
C_SOURCE = vpmovsxwd_avx512.c
ASM_SOURCES = vpmovsxwd_func.s vpmovsxwd_emu.s
ASM_OBJECTS = vpmovsxwd_func.o vpmovsxwd_emu.o

all: $(TARGET)

vpmovsxwd_func.o: vpmovsxwd_func.s
	$(AS) $(ASFLAGS) -o vpmovsxwd_func.o vpmovsxwd_func.s

vpmovsxwd_emu.o: vpmovsxwd_emu.s
	$(AS) $(ASFLAGS) -o vpmovsxwd_emu.o vpmovsxwd_emu.s

$(TARGET): $(C_SOURCE) $(ASM_OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ASM_OBJECTS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ASM_OBJECTS)

.PHONY: all run clean 


