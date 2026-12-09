#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "params.h"
#include "api.h"
#include "ctru.h"
#include "randombytes.h"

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

#ifndef RUNS
#define RUNS 5
#endif
#ifndef SEED
#define SEED 0
#endif
void randombytes_init(uint32_t s);

static void print_hex(const unsigned char *b, int n) { for (int i = 0; i < n; i++) printf("%02x", b[i]); }

#ifndef QUIET
#define QUIET 0
#endif
typedef struct { uint32_t mn, mx; uint64_t sum; } stat_t;
static void st_add(stat_t *s, uint32_t v) { if (v < s->mn) s->mn = v; if (v > s->mx) s->mx = v; s->sum += v; }
static void st_print(const char *n, stat_t *s, int runs) {
  printf("%-7s min %lu  max %lu  mean %lu cycles\n", n, (unsigned long)s->mn, (unsigned long)s->mx, (unsigned long)(s->sum / runs));
}

int main(void) {
  uint32_t t0, t1, tk, te, td; uint16_t st;
  stat_t sk_ = {0xFFFFFFFF, 0, 0}, se = {0xFFFFFFFF, 0, 0}, sd = {0xFFFFFFFF, 0, 0};
  uint16_t match = 0, distinct_hint = 0; unsigned char first_key[CTRU_SHAREDKEYBYTES];
  uart_init(); timer_init();
  printf("CTRU-Light on AVR (simavr): %d runs, SEED=%lu\n", RUNS, (unsigned long)SEED);
  printf("pk=%u B, sk=%u B, ct=%u B\n", (unsigned)CTRU_KEM_PUBLICKEYBYTES, (unsigned)CTRU_KEM_SECRETKEYBYTES, (unsigned)CTRU_KEM_CIPHERTEXTBYTES);
  if (SEED) randombytes_init((uint32_t)SEED);

  for (int r = 1; r <= RUNS; r++) {
    stack_paint(); t0 = cycles(); kem_keygen(pk, sk);  t1 = cycles(); tk = t1 - t0; st = stack_used();
    if (!QUIET) { printf("\n--- run %d ---\nKeyGen: %lu cycles, stack %u B\n  pk[0..7] = ", r, (unsigned long)tk, st); print_hex(pk, 8); printf("\n"); }
    stack_paint(); t0 = cycles(); kem_enc(pk, k1, ct); t1 = cycles(); te = t1 - t0; st = stack_used();
    if (!QUIET) printf("Encaps: %lu cycles, stack %u B\n", (unsigned long)te, st);
    stack_paint(); t0 = cycles(); kem_dec(sk, ct, k2); t1 = cycles(); td = t1 - t0; st = stack_used();
    int ok = memcmp(k1, k2, CTRU_SHAREDKEYBYTES) == 0;
    if (!QUIET) {
      printf("Decaps: %lu cycles, stack %u B\n  key Encaps = ", (unsigned long)td, st); print_hex(k1, CTRU_SHAREDKEYBYTES);
      printf("\n  key Decaps = "); print_hex(k2, CTRU_SHAREDKEYBYTES); printf("\nShared keys %s\n", ok ? "MATCH" : "DIFFER");
    } else {
      printf("run %3d: KeyGen %lu  Encaps %lu  Decaps %lu  key ", r, (unsigned long)tk, (unsigned long)te, (unsigned long)td);
      print_hex(k1, 4); printf("..  %s\n", ok ? "MATCH" : "DIFFER");
    }
    st_add(&sk_, tk); st_add(&se, te); st_add(&sd, td); match += ok;
    if (r == 1) memcpy(first_key, k1, CTRU_SHAREDKEYBYTES);
    else if (memcmp(first_key, k1, CTRU_SHAREDKEYBYTES) != 0) distinct_hint++;
  }

  printf("\n===== SUMMARY over %d runs =====\n", RUNS);
  st_print("KeyGen", &sk_, RUNS); st_print("Encaps", &se, RUNS); st_print("Decaps", &sd, RUNS);
  printf("Shared keys MATCH in %u / %d runs\n", match, RUNS);
  printf("Runs whose key differs from run 1: %u / %d\n", distinct_hint, RUNS - 1);

  { unsigned char b[1]; randombytes_init(0); t0 = cycles(); randombytes(b, 1); t1 = cycles();
    printf("RNG refill (randombytes_regen, 2x surf): %lu cycles\n", (unsigned long)(t1 - t0));
    t0 = cycles(); randombytes(b, 1); t1 = cycles();
    printf("RNG next byte (no refill): %lu cycles\n", (unsigned long)(t1 - t0)); }

  printf("\n--- tamper test: flip 1 bit of the ciphertext ---\n");
  ct[0] ^= 0x01;
  kem_dec(sk, ct, k2);
  printf("  key Encaps = "); print_hex(k1, CTRU_SHAREDKEYBYTES); printf("\n");
  printf("  key Decaps = "); print_hex(k2, CTRU_SHAREDKEYBYTES); printf("\n");
  printf("Shared keys %s (expected DIFFER: implicit rejection)\n", memcmp(k1, k2, CTRU_SHAREDKEYBYTES) == 0 ? "MATCH" : "DIFFER");
  printf("DONE\n");
  cli(); for (;;) { asm volatile("sleep"); }
}
