# Build and run the MPS2 AN385 bare-metal firmware.
#
#   make            build build/firmware.elf
#   make run        build and run under qemu-system-arm (Ctrl-A X to quit)
#   make clean      remove build/
#
# Requires an Arm GNU toolchain (arm-none-eabi-gcc) and qemu-system-arm
# in PATH. On Windows run make from Git Bash or MSYS2.

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
SIZE    := $(CROSS)size
QEMU    ?= qemu-system-arm
PYTHON  ?= python3

SRC_DIR := src
INC_DIR := include
BUILD   := build

OBJ := $(BUILD)/startup.o \
       $(BUILD)/main.o \
       $(BUILD)/uart.o \
       $(BUILD)/checks.o \
       $(BUILD)/handlers.o

CFLAGS  := -mcpu=cortex-m3 -mthumb -O2 -g -std=c11 \
           -Wall -Wextra -Wshadow -ffreestanding -fno-builtin \
           -I$(INC_DIR)
LDFLAGS := -T linker.ld -nostdlib -Wl,--gc-sections \
           -Wl,-Map=$(BUILD)/firmware.map

ELF := $(BUILD)/firmware.elf

.PHONY: all run capture clean

all: $(ELF)

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/startup.o: $(SRC_DIR)/startup.s | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJ) linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJ) -o $@
	$(SIZE) $@

run: $(ELF)
	$(QEMU) -M mps2-an385 -cpu cortex-m3 -nographic -kernel $(ELF)

# Run for 3 seconds, dump the UART log, exit (for regression / evidence).
capture: $(ELF)
	$(PYTHON) tools/capture.py $(ELF) $(BUILD)/uart.txt 3

clean:
	rm -rf $(BUILD)
