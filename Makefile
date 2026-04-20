TARGET  = rtos
CC      = arm-none-eabi-gcc
AS      = arm-none-eabi-as
LD      = arm-none-eabi-ld
OBJCOPY = arm-none-eabi-objcopy
PYTHON  = python3

UART0_TX_PIN  ?= 16
UART0_RX_PIN  ?= 17
UART0_BAUD    ?= 115200
UART0_CLOCK_HZ ?= 12000000


CFLAGS  = -mcpu=cortex-m0plus -mthumb -O0 -g -ffreestanding -nostdlib -Wall -I src/include \
	  -DUART0_TX_PIN=$(UART0_TX_PIN) -DUART0_RX_PIN=$(UART0_RX_PIN) \
	  -DUART0_BAUD=$(UART0_BAUD) -DUART0_CLOCK_HZ=$(UART0_CLOCK_HZ)
LDFLAGS = -T linker.ld -Wl,--cref,-Map=$(TARGET).map

SRCS    = src/bs2_default_padded_checksummed.S src/startup.S src/pendsv.S src/main.c src/uart.c src/systick.c src/sleep.c src/printf.c src/malloc.c src/sbrk.c src/scheduler.c src/task.c src/tasking_test.c
OBJS    = $(patsubst src/%.S, build/%.o, \
           $(patsubst src/%.c, build/%.o, $(SRCS)))

all: $(TARGET).elf flash.uf2

build/%.o: src/%.S | build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,--start-group $^ -lgcc -Wl,--end-group -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash.uf2: $(TARGET).bin tools/bin2uf2.py
	$(PYTHON) tools/bin2uf2.py $< $@

build:
	mkdir -p build

clean:
	rm -rf build $(TARGET).elf $(TARGET).bin $(TARGET).map flash.uf2

# Run in QEMU
run: $(TARGET).elf
	qemu-system-arm \
	  -machine raspi-pico \
	  -cpu cortex-m0plus \
	  -kernel $(TARGET).elf \
	  -nographic \
	  -serial mon:stdio

# Run with GDB stub (waits for debugger on :1234)
debug: $(TARGET).elf
	qemu-system-arm \
	  -machine raspi-pico \
	  -cpu cortex-m0plus \
	  -kernel $(TARGET).elf \
	  -nographic \
	  -serial mon:stdio \
	  -s -S