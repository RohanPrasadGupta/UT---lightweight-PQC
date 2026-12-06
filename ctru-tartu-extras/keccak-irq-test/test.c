#include <stdio.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "fips202.h"
ISR(TIMER0_OVF_vect){ volatile uint8_t x=0; x++; }
static int up(char c, FILE *f){(void)f;while(!(UCSR0A&(1<<UDRE0)));UDR0=c;return 0;}
static FILE o=FDEV_SETUP_STREAM(up,NULL,_FDEV_SETUP_WRITE);
int main(void){UCSR0B=1<<TXEN0;stdout=&o;TCCR0B=1;TIMSK0=1;sei();unsigned char h[32];unsigned char m[3]={'a','b','c'};
sha3_256(h,m,3);cli();printf("abc:");for(int i=0;i<32;i++)printf("%02x",h[i]);printf("\n");cli();for(volatile long d=0;d<20000;d++);asm volatile("sleep");for(;;);}
