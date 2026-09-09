
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include "rsa.h"
#include "hmac.h"
/* \see 
    [RFC8017] PKCS #1: RSA Cryptography Specifications Version 2.2, November 2016
        (https://datatracker.ietf.org/doc/html/rfc8017)
    [RFC8018] PKCS #5: Password-Based Cryptography Specification Version 2.1, 
        (https://datatracker.ietf.org/doc/html/rfc8018)
    [RFC8702] Use of the SHAKE One-Way Hash Functions in the Cryptographic Message Syntax (CMS), January 2020
        (https://datatracker.ietf.org/doc/html/rfc8702)
    [RFC9688] Use of the SHA3 One-Way Hash Functions in the Cryptographic Message Syntax (CMS), November 2024
        (https://datatracker.ietf.org/doc/html/rfc9688)
 */
static int rsa_decrypt(mpz_t cipher, RSA_PrivateKey * pKey);
static int rsa_encrypt(mpz_t cipher, RSA_Key * pKey);

static const uint8_t hash_tag_md5[]
    = {0x30,0x20,0x30,0x0c,0x06,0x08,0x2a,0x86,0x48,0x86,0xf7,0x0d,0x02,0x05,     0x05,0x00, 0x04, 0x10};
static const uint8_t hash_tag_sha1[]
    = {0x30,0x21,0x30,0x09,0x06,0x05,0x2b,0x0e,0x03,0x02,0x1a,                    0x05,0x00, 0x04, 0x14};
static const uint8_t hash_tag_ripemd160[]
    = {0x30,0x21,0x30,0x09,0x06,0x05,0x2b,0x24,0x03,0x02,0x01,                    0x05,0x00, 0x04, 0x14};
static const uint8_t hash_tag_sha256[]
    = {0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01,0x05,0x00, 0x04, 0x20};
static const uint8_t hash_tag_sha384[]
    = {0x30,0x41,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x02,0x05,0x00, 0x04, 0x30};
static const uint8_t hash_tag_sha512[]
    = {0x30,0x51,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x03,0x05,0x00, 0x04, 0x40};
static const uint8_t hash_tag_sha3_224[]
    = {0x30,0x2d,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x07,0x05,0x00, 0x04, 0x1c};
static const uint8_t hash_tag_sha3_256[]
    = {0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x08,0x05,0x00, 0x04, 0x20};
static const uint8_t hash_tag_sha3_384[]
    = {0x30,0x41,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x09,0x05,0x00, 0x04, 0x30};
static const uint8_t hash_tag_sha3_512[]
    = {0x30,0x51,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x0a,0x05,0x00, 0x04, 0x40};
static const uint8_t hash_tag_shake128[]
    = {0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x0b,0x05,0x00, 0x04, 0x20};
static const uint8_t hash_tag_shake256[]
    = {0x30,0x51,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x0c,0x05,0x00, 0x04, 0x40};
/*
Algorithm,          OID,             DigestInfo prefix (hex),                                 Hash len
SHA256     2.16.840.1.101.3.4.2.1,   30 31 30 0d 06 09 60 86 48 01 65 03 04 02 01 05 00 04 20,  32
SHA384     2.16.840.1.101.3.4.2.2,   30 41 30 0d 06 09 60 86 48 01 65 03 04 02 02 05 00 04 30,  48
SHA512     2.16.840.1.101.3.4.2.3,   30 51 30 0d 06 09 60 86 48 01 65 03 04 02 03 05 00 04 40,  64
SHA224     2.16.840.1.101.3.4.2.4,   30 2d 30 0d 06 09 60 86 48 01 65 03 04 02 04 05 00 04 1c,  28
SHA512-224 2.16.840.1.101.3.4.2.5,   30 2d 30 0d 06 09 60 86 48 01 65 03 04 02 05 05 00 04 1c,  28
SHA512-256 2.16.840.1.101.3.4.2.6,   30 31 30 0d 06 09 60 86 48 01 65 03 04 02 06 05 00 04 20,  32
SHA3-224   2.16.840.1.101.3.4.2.7,   30 2d 30 0d 06 09 60 86 48 01 65 03 04 02 07 05 00 04 1c,  28
SHA3-256   2.16.840.1.101.3.4.2.8,   30 31 30 0d 06 09 60 86 48 01 65 03 04 02 08 05 00 04 20,  32
SHA3-384   2.16.840.1.101.3.4.2.9,   30 41 30 0d 06 09 60 86 48 01 65 03 04 02 09 05 00 04 30,  48
SHA3-512   2.16.840.1.101.3.4.2.10,  30 51 30 0d 06 09 60 86 48 01 65 03 04 02 0a 05 00 04 40,  64
SHAKE128   2.16.840.1.101.3.4.2.11,  30 31 30 0d 06 09 60 86 48 01 65 03 04 02 0b 05 00 04 20,  32
SHAKE256   2.16.840.1.101.3.4.2.12,  30 51 30 0d 06 09 60 86 48 01 65 03 04 02 0c 05 00 04 40,  64
id-sha3-224 OBJECT IDENTIFIER ::= { hashAlgs 7 }
id-sha3-256 OBJECT IDENTIFIER ::= { hashAlgs 8 }
id-sha3-384 OBJECT IDENTIFIER ::= { hashAlgs 9 }
id-sha3-512 OBJECT IDENTIFIER ::= { hashAlgs 10 }
id-shake128 OBJECT IDENTIFIER ::= { hashAlgs 11 }
id-shake256 OBJECT IDENTIFIER ::= { hashAlgs 12 }
id-hmacWithSHA3-224 OBJECT IDENTIFIER ::= { hashAlgs 13 }
id-hmacWithSHA3-256 OBJECT IDENTIFIER ::= { hashAlgs 14 }
id-hmacWithSHA3-384 OBJECT IDENTIFIER ::= { hashAlgs 15 }
id-hmacWithSHA3-512 OBJECT IDENTIFIER ::= { hashAlgs 16 }
id-shake256-len OBJECT IDENTIFIER ::= { hashAlgs 17 }
id-shake256-len OBJECT IDENTIFIER ::= { hashAlgs 18 }
id-kmac128 OBJECT IDENTIFIER ::= { hashAlgs 19 }
id-kmac256 OBJECT IDENTIFIER ::= { hashAlgs 20 }
id-KMACXOF128 OBJECT IDENTIFIER ::= { hashAlgs 21 }
id-KMACXOF256 OBJECT IDENTIFIER ::= { hashAlgs 22 }


https://datatracker.ietf.org/doc/html/rfc8702

DigestInfo содержит два поля длины и может быть определен по шаблону:
    ENCODE_DIGESTINFO_SHA(sha256, 0x01, SHA256_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha384, 0x02, SHA384_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha512, 0x03, SHA512_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha224, 0x04, SHA224_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha512_224, 0x05, SHA224_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha512_256, 0x06, SHA256_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha3_224, 0x07, SHA224_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha3_256, 0x08, SHA256_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha3_384, 0x09, SHA384_DIGEST_LENGTH)
    ENCODE_DIGESTINFO_SHA(sha3_512, 0x0a, SHA512_DIGEST_LENGTH)

GOST R 34.11-94         1.2.643.2.2.9       старый российский
GOST R 34.11-2012(256)  1.2.643.7.1.1.2.2   Стрибог-256
GOST R 34.11-2012(512)  1.2.643.7.1.1.2.3   Стрибог-512

Применение
Среда,      Типичные алгоритмы
TLS/X.509   SHA-256, SHA-384, SHA-512
Старые      SHA-1, MD5
Zynq-7000   SHA-256 + RSA 2048
Zynq UltraScale+,   SHA-3 (NIST / Keccak)
BMU .sig    Detached signature
ГОСТ        Стрибог-256/512
Китай(GM/T) SM3


DER encoded digestInfo + Hash
static const uint8_t sha3_256_digestInfo[] = {
    0x30, 0x31,                         // SEQUENCE, length 0x31 =(Hash_len(32) + DigestInfo(17))
    0x30, 0x0d,                         // SEQUENCE AlgorithmIdentifier 
      0x06, 0x09,                       // OID
        0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x08,  // SHA3-256
      0x05, 0x00,                       // NULL parameters
    0x04, 0x20                          // OCTET STRING, length 32
    + Hash 32 bytes
};

    \see EMSA-PKCS1-v1_5 T-создается из DER идентификатора хеша и Hash()
    PKCS #1 signature block:
    EM = 0x00 || 0x01 || PS (0xFF…) || 0x00 || DigestInfo || Hash

    \todo установить разные варианты hash через "hmac.h"
 */

static void pkcs_encode(int md, uint8_t* em, int emlen, const uint8_t* digest)// uint8_t* msg, int mlen
{
    int hlen = 0;
    const uint8_t *tag = NULL;
    switch(md){
    case MD_MD5:        tag = hash_tag_md5;      hlen = 16; break;
    default:
    case MD_SHA1:       tag = hash_tag_sha1;     hlen = 20; break;
    case MD_SHA256:     tag = hash_tag_sha256;   hlen = 32; break;
    case MD_SHA384:     tag = hash_tag_sha384;   hlen = 48; break;
    case MD_SHA512:     tag = hash_tag_sha512;   hlen = 64; break;
    case MD_SHA3_256:   tag = hash_tag_sha3_256; hlen = 32; break;
    case MD_SHA3_384:   tag = hash_tag_sha3_384; hlen = 48; break;
    case MD_SHA3_512:   tag = hash_tag_sha3_384; hlen = 64; break;
    case MD_SHAKE128:   tag = hash_tag_shake128; hlen = 32; break;
    case MD_SHAKE256:   tag = hash_tag_shake256; hlen = 64; break;
    }

    int tlen = tag[1]+2/* sizeof(tag)*/, plen = emlen - tlen - 3;
    em[0] = 0x00, em[1] = 0x01;
    __builtin_memset(&em[2], 0xFF, plen);
    em[2+plen] = 0x00;

    __builtin_memcpy(&em[3+plen], tag, tlen-hlen);
    __builtin_memcpy(&em[emlen-hlen], digest, hlen);

    // const MDigest* m= digest_select(md);
    // if (m) m->digest(msg, mlen, &em[emlen-hlen]);
}
int rsa_pkcs_verify(const mpz_t sign, RSA_Key * pKey, const uint8_t* msg, int mlen)
{
    int md = MD_SHA256;
    const MDigest* m= digest_select(md);
    uint8_t digest[m->hash_len];
    if (!m) return -1;
    m->digest(msg, mlen, digest);
    return rsa_pkcs_verify_hash(sign, pKey, digest);
}
int rsa_pkcs_verify_hash(const mpz_t sig, RSA_Key * pKey, const uint8_t* digest)
{
    int xlen = pKey->klen/MPZ_LIMB_BITS;
    mpz_limb sign[xlen] MPZ_ALIGN;
    mpz_mov(sign, sig, xlen);
    rsa_encrypt(sign, pKey);
    mpz_limb em[xlen] MPZ_ALIGN;
    pkcs_encode(MD_SHA256, (uint8_t*)em, pKey->klen>>3, digest);
    return mpz_equ(em, sign, xlen);
}
static int rsa_encrypt(mpz_t cipher, RSA_Key * pKey)
{
    int xlen = pKey->klen/MPZ_LIMB_BITS;
    mpz_to_octets(cipher, cipher, xlen);
    mpz_powm_ui  (cipher, cipher, pKey->e, pKey->n, xlen);
    mpz_to_octets(cipher, cipher, xlen);
    return 0;
}
static int rsa_decrypt(mpz_t cipher, RSA_PrivateKey* pKey)
{
    int xlen = pKey->klen/MPZ_LIMB_BITS;
    mpz_limb x[xlen] MPZ_ALIGN;
    mpz_limb cp[xlen>>1] MPZ_ALIGN;
    mpz_mov(x, cipher, xlen);
    mpz_mod(x, xlen, pKey->p, xlen>>1);
    mpz_mov(cp, x, xlen>>1);
    mpz_limb *cq=cipher;
    mpz_mod(cipher, xlen, pKey->q, xlen>>1);
    mpz_limb *m1 = cp;
    mpz_powm(m1, cp, pKey->dP, pKey->p, xlen>>1);
    mpz_limb *m2 = x;
    mpz_powm(m2, cq, pKey->dQ, pKey->q, xlen>>1);
    mpz_limb *h = m1;
    int cy = mpz_sub(m1, m2, xlen>>1);
    if (cy<0) cy += mpz_add(h, pKey->p, xlen>>1);
    mpz_mulm(h, h, pKey->qInv, pKey->p, xlen>>1);
    mpz_limb *m = cipher;
    mpz_mul(m, pKey->q, h, xlen>>1);
    mpz_clr(&m2[xlen>>1], xlen>>1);
    mpz_add(m, m2, xlen);
    mpz_to_octets(cipher, m, xlen);
    return 0;
}
int rsa_pkcs_sign(const mpz_t sign, RSA_PrivateKey * pKey, const uint8_t* msg, int mlen)
{
    int md = MD_SHA256;
    const MDigest* m= digest_select(md);
    uint8_t digest[m->hash_len];
    if (!m) return -1;
    m->digest(msg, mlen, digest);

    pkcs_encode(MD_SHA256, (uint8_t*)sign, pKey->klen>>3, digest);

    mpz_to_octets(sign, sign, pKey->klen/MPZ_LIMB_BITS);
    rsa_decrypt(sign, pKey);
    return rsa_pkcs_sign_hash(sign, pKey, digest);
}
int rsa_pkcs_sign_hash(const mpz_t sign, RSA_PrivateKey * pKey, const uint8_t* digest)
{
    pkcs_encode(MD_SHA256, (uint8_t*)sign, pKey->klen>>3, digest);
    mpz_to_octets(sign, sign, pKey->klen/MPZ_LIMB_BITS);
    rsa_decrypt(sign, pKey);
    return 0;
}
RSA_PrivateKey *rsa_private_key_new(int klen){
    void* d = malloc(sizeof(RSA_PrivateKey)+5*(klen>>4));
    RSA_PrivateKey *pKey = d;
    pKey->klen = klen;
    d+= sizeof(RSA_PrivateKey);
    pKey->p = d + 0*(klen>>4);
    pKey->q = d + 1*(klen>>4);
    pKey->dP = d + 2*(klen>>4);
    pKey->dQ = d + 3*(klen>>4);
    pKey->qInv = d + 4*(klen>>4);
    return pKey;
}
RSA_Key *rsa_key_new(int klen){
    void* d = malloc(sizeof(RSA_Key)+(klen>>3));
    RSA_Key *Key = d;
    Key->klen = klen;
    Key->n = d + sizeof(RSA_Key);
    return Key;
}

#if 0
static inline unsigned int char2bin(char ch) {
    unsigned int val=0;
    if (ch>='0' && ch<='9') val = ch-'0';
    else if (ch>='a' && ch<='f') val = ch-'a'+10;
    else if (ch>='A' && ch<='F') val = ch-'A'+10;
    return val;
}
int str_from_hex(uint8_t* x, char* m, int mlen)
{
    if (mlen<0) mlen = __builtin_strlen(m);
    unsigned int val = 0;
    int i = 0, j=0, sh=0;
    while (i<mlen)
    {
        while (i<mlen && m[i]==' ')i++;
        if (i==mlen) break;
        val = (val<<4) | char2bin(m[i]);
        if (sh) {
            x[j++] = val;
            val = 0;
        }
        sh = 1-sh;
        i++;
    }
    return j;
}
// \see I2OSP - Integer-to-Octet-String primitive
// \see OS2IP - Octet-String-to-Integer primitive
int mpz_from_hex(mpz_t x, int xlen, char* m, int mlen)
{
    if (mlen<0) mlen = __builtin_strlen(m);
    mpz_uint val = 0;
    mpz_limb xval= MPZ_ZERO;
    int i = mlen, j=0, sh=0, k=0;
    while (i>0)
    {
        i--;
        while (i>0 && m[i]==' ')--i;
        //val = char2bin(m[i]);
        val = val | ((mpz_uint) char2bin(m[i])<<sh);
        sh+=4;
        if ((sh&(MPZ_UINT_BITS-1))==0) {
            xval[k++] = val;
            if (k == MPZ_LIMB_BITS/MPZ_UINT_BITS) {
                x[j++]=xval,k=0;
                xval = MPZ_ZERO;
            }
            sh=0, val = 0;
        }
    }
    if (sh!=0) xval[k++] = val;
    if (k!=0) x[j++] = xval;
    for (i=j;i<xlen;i++) x[i]=MPZ_ZERO;
    return j;
}
#endif