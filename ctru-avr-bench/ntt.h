#ifndef NTT_H
#define NTT_H

#include <stdint.h>
#include "params.h"

extern int16_t zetas[128]  __attribute__((aligned(256)));
extern void basemul_asm(int16_t *r, const int16_t *a, const int16_t *b, int16_t zeta);
extern void ntt_asm(int16_t a[512]);
extern void invntt_asm(int16_t a[512]);
extern void get_sq_asm(int16_t sq[8], const int16_t a[4]);
extern int baseinv_det_asm(int16_t b[4], int16_t sq_fq[8], const int16_t a[4], int16_t zeta);

int baseinv_asm(int16_t b[4], const int16_t a[4], int16_t zeta);

#endif
