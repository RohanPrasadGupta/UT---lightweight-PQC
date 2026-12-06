/* Calibration: does the Timer1-based counter report the true number of CPU cycles? */
#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>
static volatile uint16_t ovf = 0;
ISR(TIMER1_OVF_vect) { ovf++; }
static uint32_t cycles(void){ uint8_t s=SREG; cli(); uint16_t t=TCNT1; uint16_t o=ovf;
  if ((TIFR1 & (1<<TOV1)) && t < 0x8000) o++; SREG=s; return ((uint32_t)o<<16)|t; }
static int up(char c, FILE *f){(void)f; while(!(UCSR0A&(1<<UDRE0))); UDR0=c; return 0;}
static FILE o = FDEV_SETUP_STREAM(up, NULL, _FDEV_SETUP_WRITE);
int main(void){
  UCSR0B=1<<TXEN0; stdout=&o; TCCR1A=0; TCCR1B=1<<CS10; TIMSK1=1<<TOIE1; sei();
  uint32_t a,b,e;
  a=cycles(); b=cycles(); e=b-a; printf("empty measurement      : %lu cycles (overhead)\n",(unsigned long)e);
  a=cycles(); __builtin_avr_delay_cycles(1000);    b=cycles(); printf("delay 1,000 cycles     : %lu\n",(unsigned long)(b-a-e));
  a=cycles(); __builtin_avr_delay_cycles(100000);  b=cycles(); printf("delay 100,000 cycles   : %lu\n",(unsigned long)(b-a-e));
  a=cycles(); __builtin_avr_delay_cycles(1000000); b=cycles(); printf("delay 1,000,000 cycles : %lu\n",(unsigned long)(b-a-e));
  a=cycles(); __builtin_avr_delay_cycles(3000000); b=cycles(); printf("delay 3,000,000 cycles : %lu\n",(unsigned long)(b-a-e));
  printf("DONE\n"); cli(); for(volatile long d=0; d<20000; d++); asm volatile("sleep"); for(;;);
}
