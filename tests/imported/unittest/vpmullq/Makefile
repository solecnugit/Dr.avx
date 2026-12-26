CC = gcc
AS = as
CFLAGS = -mavx512f -mavx512bw -g
ASFLAGS = -64

TARGET = vpmullq_avx512
C_SOURCE = vpmullq_avx512.c

# Specific assembly sources and objects
FUNC_ASM = vpmullq_func.s
EMU_ASM = vpmullq_emu.s
FUNC_OBJ = vpmullq_func.o
EMU_OBJ = vpmullq_emu.o
ALL_OBJS = $(FUNC_OBJ) $(EMU_OBJ)

all: $(TARGET)

# Build individual object files
$(FUNC_OBJ): $(FUNC_ASM)
	$(AS) $(ASFLAGS) -o $(FUNC_OBJ) $(FUNC_ASM)

$(EMU_OBJ): $(EMU_ASM)
	$(AS) $(ASFLAGS) -o $(EMU_OBJ) $(EMU_ASM)

# Build final executable
$(TARGET): $(C_SOURCE) $(ALL_OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ALL_OBJS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ALL_OBJS)

# Build just the hardware version (if needed)
hw_only: $(C_SOURCE) $(FUNC_OBJ)
	$(CC) $(CFLAGS) -o $(TARGET)_hw $(C_SOURCE) $(FUNC_OBJ) -DUSE_HW_ONLY

# Build just the emulation version (if needed)  
emu_only: $(C_SOURCE) $(EMU_OBJ)
	$(CC) $(CFLAGS) -o $(TARGET)_emu $(C_SOURCE) $(EMU_OBJ) -DUSE_EMU_ONLY

.PHONY: all run clean hw_only emu_only 
