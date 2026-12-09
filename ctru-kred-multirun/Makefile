MCU   ?= atmega1284p
F_CPU ?= 20000000UL
CC = avr-gcc
RUNS ?= 5
SEED ?= 0
QUIET ?= 0
CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -DRUNS=$(RUNS) -DSEED=$(SEED) -DQUIET=$(QUIET) -O3 -Wall -std=gnu99 -ffunction-sections -fdata-sections -I. -Iascon-hash -Isha3
ASFLAGS = -mmcu=$(MCU) -x assembler-with-cpp -I. -Iascon-hash -Isha3
LDFLAGS = -mmcu=$(MCU) -Wl,--gc-sections
SRCS = $(wildcard *.c) $(wildcard ascon-hash/*.c) $(wildcard sha3/*.c)
ASMS = $(wildcard *.S) $(wildcard ascon-hash/*.S) $(wildcard sha3/*.S)
OBJS = $(SRCS:.c=.o) $(ASMS:.S=.o)

all: ctru.elf
	avr-size ctru.elf
ctru.elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
%.o: %.S
	$(CC) $(ASFLAGS) -c $< -o $@
run: ctru.elf
	simavr -m $(MCU) -f 20000000 ctru.elf
clean:
	rm -f $(OBJS) ctru.elf *.bak
