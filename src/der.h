#ifndef _DER_H
#define _DER_H

#include <stdint.h>
#define ASN_CLASS_UNIVERSAL     (0x0<<6)
#define ASN_CLASS_APPLICATION   (0x1<<6)
#define ASN_CLASS_CONTEXT       (0x2<<6)
#define ASN_CLASS_PRIVATE       (0x3<<6)
#define ASN_CLASS_CONSTRUCTIVE  (0x1<<5)
#define ASN_CONTEXT(n)          (((n)<<0)|ASN_CLASS_CONTEXT)

#define ASN_TYPE_STRUCT         0x30// (ASN_CLASS_CONSTRUCTIVE | 0x10)
#define ASN_TYPE_SET            0x31// (ASN_CLASS_CONSTRUCTIVE | 0x11)
#define ASN_TYPE_CHOICE         0x00
#define ASN_TYPE_ANY            0x00

#define ASN_TYPE_BOOL           (ASN_CLASS_UNIVERSAL | 0x01)
#define ASN_TYPE_NUMBER         (ASN_CLASS_UNIVERSAL | 0x02)
#define ASN_TYPE_BIT_STRING     (ASN_CLASS_UNIVERSAL | 0x03)
#define ASN_TYPE_OCTETS         (ASN_CLASS_UNIVERSAL | 0x04)
#define ASN_TYPE_NULL           (ASN_CLASS_UNIVERSAL | 0x05)
#define ASN_TYPE_OID            (ASN_CLASS_UNIVERSAL | 0x06)

#define ASN_TYPE_REAL           (ASN_CLASS_UNIVERSAL | 0x09)
#define ASN_TYPE_ENUMERATED     0x0a

#define ASN_TYPE_UTF8String     0x0c
#define ASN_TYPE_NumericString  0x12
#define ASN_TYPE_PrintableString 0x13
#define ASN_TYPE_TeletexString  0x14 // deprecated
#define ASN_TYPE_IA5String      0x16
#define ASN_TYPE_UTCTime        0x17
#define ASN_TYPE_GeneralizedTime 0x18
#define ASN_TYPE_VisibleString  0x1a
#define ASN_TYPE_GeneralString  0x1b
#define ASN_TYPE_UniversalString 0x1c
#define ASN_TYPE_STRING         0x1d
#define ASN_TYPE_BMPString      0x1e // unicode 2 byte

#include <stdint.h>
int der_encode_uint64(uint8_t *buf, uint64_t value);
int der_encode_length(uint8_t *buf, int length);
int der_encode_type  (uint8_t *buf, uint32_t type_id, uint32_t class_id);
int der_encode_oid   (uint8_t *buf, const char* name);

uint8_t* der_decode_length(const uint8_t * data, int * length);

#endif//_DER_H