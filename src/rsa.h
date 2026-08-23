//
#ifndef RSA_H
#define RSA_H

#include "mpz.h"
#include <stdio.h>

typedef struct _RSA_Key RSA_Key;
typedef struct _RSA_PrivateKey RSA_PrivateKey;
struct _RSA_Key
{
    int klen;       //!< Длина модуля в битах
    unsigned int e; //!< public exponent
    mpz_t n;        //!< modulus (public key)
};
struct _RSA_PrivateKey
{
    int klen;
    mpz_t p;
    mpz_t q;
    mpz_t dP;
    mpz_t dQ;
    mpz_t qInv;
};
// int mpz_from_hex(mpz_t x, int xlen, char* m, int mlen);
int rsa_pkcs_sign(mpz_t sign, RSA_PrivateKey * pKey, uint8_t* msg, int mlen);
int rsa_pkcs_verify(mpz_t sign, RSA_Key * pKey, uint8_t* msg, int mlen);
int rsa_pkcs_verify_hash(mpz_t sign, RSA_Key * pKey, uint8_t* digest);
int rsa_pkcs_verify_file(mpz_t sign, RSA_Key * pKey, FILE* fp);
#endif
