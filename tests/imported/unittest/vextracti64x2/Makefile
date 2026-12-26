CC = gcc
AS = as
CFLAGS = -mavx512f -g
ASFLAGS = -64

TARGET = vextracti64x2_avx512
C_SOURCE = vextracti64x2_avx512.c

# Assembly sources & objects
FUNC_ASM = vextracti64x2_func.s
EMU_ASM = vextracti64x2_emu.s
FUNC_OBJ = vextracti64x2_func.o
EMU_OBJ = vextracti64x2_emu.o
ALL_OBJS = $(FUNC_OBJ) $(EMU_OBJ)

all: $(TARGET)

$(FUNC_OBJ): $(FUNC_ASM)
	$(AS) $(ASFLAGS) -o $(FUNC_OBJ) $(FUNC_ASM)

$(EMU_OBJ): $(EMU_ASM)
	$(AS) $(ASFLAGS) -o $(EMU_OBJ) $(EMU_ASM)

$(TARGET): $(C_SOURCE) $(ALL_OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(C_SOURCE) $(ALL_OBJS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(ALL_OBJS)

hw_only: $(C_SOURCE) $(FUNC_OBJ)
	$(CC) $(CFLAGS) -o $(TARGET)_hw $(C_SOURCE) $(FUNC_OBJ) -DUSE_HW_ONLY

emu_only: $(C_SOURCE) $(EMU_OBJ)
	$(CC) $(CFLAGS) -o $(TARGET)_emu $(C_SOURCE) $(EMU_OBJ) -DUSE_EMU_ONLY

.PHONY: all run clean hw_only emu_only 