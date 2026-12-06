# SHA3-256("abc") computed while a timer interrupt keeps firing.
# Correct answer: 3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532
MCU = atmega1284p
run:
	@avr-gcc -mmcu=$(MCU) -O3 -I. test.c fips202.c -x assembler-with-cpp keccak_original.S -o orig.elf
	@avr-gcc -mmcu=$(MCU) -O3 -I. test.c fips202.c -x assembler-with-cpp keccak_fixed.S -o fixed.elf
	@echo "--- original XKCP asm (from the repo) ---"
	@simavr -m $(MCU) orig.elf 2>&1 | grep abc || true
	@echo "--- fixed XKCP asm ---"
	@simavr -m $(MCU) fixed.elf 2>&1 | grep abc || true
	@echo "expected: abc:3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532"
clean:
	rm -f *.elf
