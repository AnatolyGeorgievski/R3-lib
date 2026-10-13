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
static inline RSA_Key *rsa_key_init(void* d, int klen) {
    RSA_Key *Key = d;
    Key->klen = klen;
    Key->n = d + sizeof(RSA_Key);
    return Key;
};

RSA_Key *rsa_key_new(int klen);
RSA_PrivateKey *rsa_private_key_new(int klen);
int rsa_key_from_pem(const uint8_t *data, size_t length, RSA_Key* publicKey);
int rsa_private_key_from_pem(const uint8_t *data, size_t length, RSA_PrivateKey* privateKey, RSA_Key* Key);

int rsa_pkcs_sign(const mpz_t sign, RSA_PrivateKey * pKey, const uint8_t* msg, int mlen);
int rsa_pkcs_sign_hash(const mpz_t sign, RSA_PrivateKey * pKey, const uint8_t* digest);
int rsa_pkcs_verify(const mpz_t sign, RSA_Key * pKey, const uint8_t* msg, int mlen);
int rsa_pkcs_verify_hash(int md_alg, const mpz_t sign, RSA_Key * pKey, const uint8_t* digest);
#endif
