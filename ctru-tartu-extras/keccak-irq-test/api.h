#ifndef API_H
#define API_H

int kem_keygen(unsigned char * pk, unsigned char * sk);
int kem_enc(unsigned char * pk, unsigned char * ss, unsigned char * ct);
int kem_dec(unsigned char * sk, unsigned char * ct, unsigned char * ss);

#endif
