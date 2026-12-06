#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "params.h"
#include "api.h"
#include "ctru.h"

/* ---- 32-bit cycle counter on Timer1 (prescaler 1) ---- */
static volatile uint16_t ovf = 0;
ISR(TIMER1_OVF_vect) { ovf++; }
static void timer_init(void) { TCCR1A = 0; TCCR1B = (1 << CS10); TIMSK1 = (1 << TOIE1); sei(); }
static uint32_t cycles(void) {
  uint8_t s = SREG; cli();
  uint16_t t = TCNT1; uint16_t o = ovf;
  if ((TIFR1 & (1 << TOV1)) && t < 0x8000) o++;
  SREG = s;
  return ((uint32_t)o << 16) | t;
}

/* ---- UART0 -> printf (simavr shows it on the terminal) ---- */
static int uart_putc(char c, FILE *f) { (void)f; while (!(UCSR0A & (1 << UDRE0))); UDR0 = c; return 0; }
static FILE uart_out = FDEV_SETUP_STREAM(uart_putc, NULL, _FDEV_SETUP_WRITE);
static void uart_init(void) { UCSR0B = (1 << TXEN0); UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); stdout = &uart_out; }

/* ---- stack measurement: paint free RAM, then see how much was overwritten ---- */
extern uint8_t __heap_start;
#define CANARY 0xA5
static void stack_paint(void) {
  uint8_t *p = &__heap_start; uint8_t *sp = (uint8_t *)SP;
  while (p < sp - 16) *p++ = CANARY;
}
static uint16_t stack_used(void) {
  uint8_t *p = &__heap_start; uint8_t *sp = (uint8_t *)SP;
  while (p < sp - 16 && *p == CANARY) p++;
  return (uint16_t)((sp - 16) - p);
}

unsigned char ct[CTRU_KEM_CIPHERTEXTBYTES] __attribute__((aligned(256)));
unsigned char sk[CTRU_KEM_SECRETKEYBYTES] __attribute__((aligned(256)));
unsigned char pk[CTRU_KEM_PUBLICKEYBYTES] __attribute__((aligned(256)));
unsigned char k1[CTRU_SHAREDKEYBYTES], k2[CTRU_SHAREDKEYBYTES];

int main(void) {
  uint32_t t0, t1; uint16_t st;
  uart_init(); timer_init();
  printf("CTRU-Light on AVR (simavr)\n");
  printf("pk=%u B, sk=%u B, ct=%u B\n", (unsigned)CTRU_KEM_PUBLICKEYBYTES, (unsigned)CTRU_KEM_SECRETKEYBYTES, (unsigned)CTRU_KEM_CIPHERTEXTBYTES);

  stack_paint(); t0 = cycles(); kem_keygen(pk, sk);  t1 = cycles(); st = stack_used();
  printf("KeyGen: %lu cycles, stack %u B\n", (unsigned long)(t1 - t0), st);

  stack_paint(); t0 = cycles(); kem_enc(pk, k1, ct); t1 = cycles(); st = stack_used();
  printf("Encaps: %lu cycles, stack %u B\n", (unsigned long)(t1 - t0), st);

  stack_paint(); t0 = cycles(); kem_dec(sk, ct, k2); t1 = cycles(); st = stack_used();
  printf("Decaps: %lu cycles, stack %u B\n", (unsigned long)(t1 - t0), st);

  printf("Shared keys %s\n", memcmp(k1, k2, CTRU_SHAREDKEYBYTES) == 0 ? "MATCH" : "DIFFER");
  printf("DONE\n");
  cli(); for (;;) { asm volatile("sleep"); }
}
