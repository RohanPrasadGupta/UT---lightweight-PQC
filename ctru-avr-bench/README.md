# CTRU-Light AVR benchmark (simavr)

Source: crypto_kem/CTRU-Light/avr implementation/avrASM-montgomery-opt-stack-ascon
from https://github.com/whYBeKim/CTRU-Light-and-PQC-on-AVR (unchanged), plus:
- main.c   : new benchmark harness (Timer1 cycle counter, UART printf, stack painting)
- Makefile : build for any AVR (MCU=...), `make run` runs it in simavr

Run:
    make            # build for ATmega1284P (16 KB SRAM)
    make run        # simulate at 20 MHz, prints cycles + stack
    make clean && make MCU=atmega4808 && make run MCU=atmega4808   # (if your simavr supports 4808)
Based on CTRU-Light AVR code by Dong, Kim et al. (MIT License, see LICENSE-CTRU-Light). main.c and Makefile are new.
