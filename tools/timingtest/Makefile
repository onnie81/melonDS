PREFIX  ?= arm-none-eabi-
CC      := $(PREFIX)gcc
LD      := $(PREFIX)ld
OBJCOPY := $(PREFIX)objcopy

CFLAGS  := -O2 -Wall -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns -nostdlib -mfloat-abi=soft
ARM9    := -march=armv5te -marm
ARM7    := -mcpu=arm7tdmi -marm

BUILD   := build

all: timingtest.nds

$(BUILD)/arm9/%.o: arm9/%.c common.h arm9/font.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(ARM9) -c $< -o $@

$(BUILD)/arm9/%.o: arm9/%.s
	@mkdir -p $(dir $@)
	$(CC) $(ARM9) -c $< -o $@

$(BUILD)/arm7/%.o: arm7/%.c common.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(ARM7) -c $< -o $@

$(BUILD)/arm7/%.o: arm7/%.s
	@mkdir -p $(dir $@)
	$(CC) $(ARM7) -c $< -o $@

$(BUILD)/arm9.elf: $(BUILD)/arm9/crt0.o $(BUILD)/arm9/main.o $(BUILD)/arm9/kernels9.o arm9/arm9.ld
	$(LD) -T arm9/arm9.ld $(filter %.o,$^) -o $@

$(BUILD)/arm7.elf: $(BUILD)/arm7/crt0.o $(BUILD)/arm7/main.o $(BUILD)/arm7/kernels7.o arm7/arm7.ld
	$(LD) -T arm7/arm7.ld $(filter %.o,$^) -o $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

timingtest.nds: $(BUILD)/arm9.bin $(BUILD)/arm7.bin tools/mkrom.py
	python3 tools/mkrom.py $(BUILD)/arm9.bin $(BUILD)/arm7.bin $@

font:
	python3 tools/mkfont.py > arm9/font.h

clean:
	rm -rf $(BUILD) timingtest.nds

.PHONY: all clean font
