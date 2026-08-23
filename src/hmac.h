#ifndef _HMAC_H
#define _HMAC_H

#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
enum {
    MD_NONE=0,
    MD_MD5,
    MD_SHA1,
    MD_SHA224,
    MD_SHA256,
    MD_SHA384,
    MD_SHA512,
    MD_SHA512_224,
    MD_SHA512_256,
    MD_SHA3_224,    // [RFC9688]
    MD_SHA3_256,
    MD_SHA3_384,
    MD_SHA3_512,
    MD_SHAKE128,    // hlen=32 [RFC8702]
    MD_SHAKE256,    // hlen=64
    MD_GOSTR341194_CP,
    MD_GOSTR341194,
    MD_STRIBOG_256,// GOST R 34.11-2012(256)
    MD_STRIBOG_512,// GOST R 34.11-2012(512)
    MD_SM3,
    MD_BLAKE2S,
    MD_BLAKE2B,
};
typedef struct _MDCtx MDigest;
struct _MDCtx {
    int id;
    const char* name;
    const unsigned int block_len;   //!< размер блока для функции HMAC
    const unsigned int hash_len;    //!< длина хеша
    const unsigned int ctx_size;    //!< длина хеша
    void (*init  )(void* ctx);
    void (*update)(void* ctx, const void* msg, unsigned int mlen);
    void (*final )(void* ctx,       void* tag, unsigned int tlen);
    void (*digest)(const uint8_t* msg, size_t mlen, uint8_t* tag);
};
void digest_register(const MDigest* );
const MDigest* digest_select(int id);
void digest(const MDigest* md, uint8_t * tag, unsigned int tlen, const uint8_t * msg, unsigned int mlen);
int  hash_file(const MDigest* md, FILE* fp, off_t size, uint8_t* hash);
// статическая регистрация хеш-функций
#define MESSAGE_DIGEST(id) \
    static const MDigest id##_digest;\
    static void __attribute__((constructor)) id##_reg(){ digest_register(&id##_digest); }\
    static const MDigest id##_digest =

void md5     (const uint8_t *data, size_t len, uint8_t *tag);
void sha1    (const uint8_t *data, size_t len, uint8_t *tag);
void sha256  (const uint8_t *data, size_t len, uint8_t *tag);
void sha512  (const uint8_t *data, size_t len, uint8_t *tag);
void sha3_224(const uint8_t *data, size_t len, uint8_t *tag);
void sha3_256(const uint8_t *data, size_t len, uint8_t *tag);
void sha3_384(const uint8_t *data, size_t len, uint8_t *tag);
void sha3_512(const uint8_t *data, size_t len, uint8_t *tag);
void shake128(const uint8_t *data, size_t len, uint8_t *tag, int d);
void shake256(const uint8_t *data, size_t len, uint8_t *tag, int d);
void keccak_256(const uint8_t *data, size_t len, uint8_t *tag);
void keccak_384(const uint8_t *data, size_t len, uint8_t *tag);
void keccak_512(const uint8_t *data, size_t len, uint8_t *tag);
#endif//_HMAC_H