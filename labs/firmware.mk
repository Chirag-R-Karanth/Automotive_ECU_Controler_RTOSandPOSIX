KERNEL ?= build/FreeRTOS-Kernel
PORT = $(KERNEL)/portable/GCC/ARM_CM4F
.PHONY: firmware
firmware:
	mkdir -p build
	arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
	  -Os -g -ffreestanding -ffunction-sections -fdata-sections -nostdlib \
	  -Wl,--gc-sections -Tfirmware/f407.ld $(CPPFLAGS) -Isrc -Ifirmware \
	  -I$(KERNEL)/include -I$(PORT) firmware/start.S firmware/board.c firmware/memory.c src/ecu.c \
	  $(KERNEL)/tasks.c $(KERNEL)/queue.c $(KERNEL)/list.c $(PORT)/port.c \
	  $(KERNEL)/portable/MemMang/heap_4.c -lgcc -o build/f407.elf
	arm-none-eabi-size build/f407.elf

.PHONY: verify
verify: firmware
	python3 verification/check.py
