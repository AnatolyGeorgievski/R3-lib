#include <inttypes.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <glib.h>

#include "der.h"
extern uint8_t* base64_dec (uint8_t *dst, const uint8_t* src, int length);

/*! \brief декодирование целых 64 битных слов
    \param [in] buf - буфер на котором производится разбор
    \param [in] count - количество байт в поле
*/
static uint64_t der_decode_int64(uint8_t *buf, int count)
{
    uint64_t value = 0;
    while (count--)
        value = (value<<8) + (*buf++);
    return value;
}

static uint8_t* der_decode_type(const uint8_t * buf, uint32_t * type_id, uint32_t * class_id)
{
    uint32_t tid = *buf++; // считаем что один байт достаточно, хотя это может быть не так
    *class_id = tid & 0xE0; // два старших бита - класс, один бит - конструктив
    tid &= 0x1F;
    if (tid == 0x1F) { // много байт в идентификаторе кодируется числом 31
        tid = 0;
        do { // единица в старшем разряде символизирует продолжение разбора.
            tid = (tid<<7) + (*buf & 0x7F);
        } while ((*buf++ & 0x80) != 0);
    }
    *type_id = tid;
    return (uint8_t*)buf;
}

/*! \brief декодирование длины поля
    \param [in] data - бинарые данные
    \param [out] len - длина поля
    \return количество разобранных октетов
*/
uint8_t* der_decode_length(const uint8_t * data, int * len)
{
    uint32_t length  = *data++;
    if (length & 0x80)
    {   // длина больше двух байт может и бывает в теории, но на правктике не встречается
        // кроме того, в теории бывает длина нулевая 0х80 - одним байтом,
        // тогда конец блока обозначается специальным тегом, 0х00 0х00
        if (length == 0x80){
            length = -1; // -1 - значит бесконечность,
        } else {
            uint32_t count = length & 0x7F;
            length = 0;
            do {
                length = (length<<8) + (*data++);
            } while (--count);
        }
    }
    if(len) *len = length;
    return (uint8_t*)data;
}
/*! \brief Поиск известного идентификатора OID
 */
const char * der_oid_get_name(uint8_t *buf, int length){
    return NULL;
}
static void der_oid_debug(uint8_t *buf, int length)
{
    uint32_t value = *buf++;
    printf(" OID:.%d.%d", value / 40, value % 40);
    value = 0;
    while (--length) {
        value = (value<<7) + (*buf & 0x7F);
        if (*buf++ & 0x80) {
        } else {
            printf(".%d", value);
            value = 0;
        }
    }
    printf("\n");
}

/*! \brief Отладка процесса декодирования данных в формате BER
Задача проверить целостность формата (validate) и
заполнить структуру данных

 */
int der_decode_debug(const uint8_t * data, int total_size, int level)
{
    uint8_t * buf = (uint8_t *)data;
    int offset = level*3;
    do { // подряд может следовать несколько полей
        uint32_t type_id, class_id;
        int length;
        uint8_t * ref = buf;
        buf = der_decode_type(buf, &type_id, &class_id);
        buf = der_decode_length(buf, &length);
//        buf += size;
        total_size-= buf-ref;
        printf("%*s%02x %02x", offset, "", class_id | type_id, length);
        if (class_id & ASN_CLASS_CONSTRUCTIVE)
        { // конструктивно
            printf(" SEQUENCE \n");
            if (length) {
                uint32_t len=0;
                do {
                    len += der_decode_debug(&buf[len], length, level+1);
                } while (length==-1 && buf[len]!=0x00);// переменная длина
                if (length == -1 && buf[len]==0x00 ){
                    printf("%*s%02x %02x конец блока\n", offset, "", buf[len], buf[len+1]);
                    if (buf[len+1]!=0x00){// todo декодировать длину, не отлажено
                        len = der_decode_length(&buf[len+1], &length) - buf;
                        len+=length;
                    } else
                        len+=2;
                    length = len;
                }
            }
        } else { // примитивно:
            if (class_id == ASN_CLASS_CONTEXT) {
                switch (type_id){
                case 0x06:
                    printf(" URL \"%-.*s\"\n", length, (char*)buf);
                    break;
                default:
                    printf(" Unknown CONTEXT type\n");
                    break;
                }
            } else
            if (class_id == ASN_CLASS_UNIVERSAL)
            {
                switch (type_id){
                case 0x00: // дошли до конца разборок
                    // вернуться на уровень выше
                    printf(" end-of-block\n");
                    return (buf - data); // разобранный размер
                    break;
                case ASN_TYPE_BOOL:
                    printf(" Boolean: %s\n", *buf?"TRUE": "FLASE");
                    break;
                case ASN_TYPE_NUMBER:
                    {
                        if (length<=8) {
                            printf(" Number: %"PRIu64"\n", der_decode_int64(buf, length));
                        } else {// big number
                            printf(" Big Number: ");
                            if (length>16) printf("\n");
                            int offs = 0;
                            while (buf[offs]==0 && offs<length) offs++;
                            for (int i=offs;i<length;i++){
                                printf("%02X", buf[i]);
                                if (((i-offs)&31)==31) printf("\n");
                            }
                        }
                    }
                    break;
                case ASN_TYPE_ENUMERATED:
                    {
                        printf(" Enum: %"PRIu64"\n", der_decode_int64(buf, length));
                    }
                    break;
                case ASN_TYPE_BIT_STRING:// bit string
                    {/*! В первом байте лежит величина сдвига битовой строки,
                         биты выравниваются по старшему
                         например, '11'b кодируется 03:02:06:c0  */
                        printf(" Bits (%d):", ((length-1)<<3)-buf[0]);
                        if (length >= 16) printf("\n");
                        for (int i=1; i<length; i++) {
                            printf(" %02X",buf[i]);
                            if ((i&0xF) == 0x0) printf("\n");
                        }
                        printf("\n");
                    }
                    break;
                case ASN_TYPE_OCTETS:// string
                    {
                        // if (ссылка на объект) то требуется разбор как для структуры
                        // else void* или uint8_t* -- просто бинарные данные
                        int dump = 1;
                        if (length>1 /*&& buf[0] == 0x30*/){
                            int dlen;
                            uint8_t *data = der_decode_length(&buf[1], &dlen);
                            if (dlen+(data - buf) == length){
                                printf(" Octets, encapsulates:\n");
                                der_decode_debug(buf, length, level+1);
                                dump=0;
                            }
                        }
                        if (dump) {
                            printf(" Octets:");
                            for (int i=0; i<length; i++) {
                                printf(" %02X",buf[i]);
                                if ((i&0xF) == 0xF) printf("\n");
                            }
                            printf("\n");
                        }
                    }
                    break;
                case ASN_TYPE_NULL:// null
                    printf(" NULL\n");
                    break;
                case ASN_TYPE_OID:// OID
                    {
                        const char * name = der_oid_get_name(buf, length);
                        if (name!=NULL) printf(" %s", name);
                        der_oid_debug(buf,length);
                    }
                    break;
                case ASN_TYPE_GeneralizedTime:
                    printf(" GMT: %c%c/%c%c/%c%c%c%c %c%c:%c%c:%c%c GMT\n",buf[6],buf[7] ,buf[4],buf[5], buf[0],buf[1],buf[2],buf[3],
                                buf[8],buf[9] ,buf[10],buf[11], buf[12],buf[13]);
                    break;
                case ASN_TYPE_UTCTime:
                    if (length>=12) printf(" UTCTime: %c%c/%c%c/20%c%c %c%c:%c%c:%c%c GMT\n",buf[4],buf[5] ,buf[2],buf[3], buf[0],buf[1],
                                buf[6],buf[7] ,buf[8],buf[9], buf[10],buf[11]);
                    else printf("\n");
                    break;
                case ASN_TYPE_BMPString:
                    {
                        // char* str = der_bmpstring_to_utf8(buf, length);
                        // printf(" %s\n", str);
                        // g_free(str);
                        // wprintf();
                        printf("\n");
                    }
                    break;
                case ASN_TYPE_IA5String:
                case ASN_TYPE_UTF8String:
                case ASN_TYPE_NumericString:
                case ASN_TYPE_PrintableString:
                case ASN_TYPE_TeletexString:// в кодировке cp1251
                    printf(" \"%-.*s\"\n", length, (char*)buf);
                    break;
                default:
                    printf("{unresolved type}\n");
                    break;
                }
            } // class_id == UNIVERSAL
            else {
            // нужен разбор по типам, вообще-то в природе существует мало дополнительных типов и все они введены в SNMPv2-SWI
            // это позволяет упростить программу разборок и ввести типы как статические
            if (class_id == ASN_CLASS_APPLICATION) {
                printf(" Application specific\n");
#if 0
                switch(type_id)
                {
                case 0x00: // IpAddress
                    printf(" IpAddress: %d.%d.%d.%d\n", buf[0], buf[1], buf[2], buf[3]);
                    break;
                case 0x01: // Counter32
                    printf(" Counter32: %lu\n", (unsigned long)der_decode_int64(buf, length));
                    break;
                case 0x02: // Gauge32
                    printf(" Gauge32: %lu\n", (unsigned long)der_decode_int64(buf, length));
                    break;
                case 0x03: // TimeTicks
                    {
                        uint32_t ticks = der_decode_int64(buf, length);
                        uint32_t TimeTicks = ticks;
                        uint32_t days = ticks / (60*60*24*100);
                        ticks = ticks % (60*60*24*100);
                        uint32_t hours = ticks / (60*60*100);
                        ticks = ticks % (60*60*100);
                        uint32_t mins = ticks / (60*100);
                        ticks = ticks % (60*100);
                        uint32_t sec = ticks / (100);
                        ticks = ticks % (100);
                        printf(" TimeTicks: (%lu) %d days, %d:%02d:%02d.%02d\n",  (unsigned long)TimeTicks, days, hours, mins, sec, ticks);
                    }
                    break;
                case 0x04: // Opaque
                    printf(" Opaque ...\n");
                    break;
                case 0x06: // Counter64
                    printf(" Counter64: %llu\n", der_decode_int64(buf, length));
                    break;
                default:
                    printf("{classified type}\n");
                    break;
                }
#endif

            } else 
            if(class_id == ASN_CLASS_CONTEXT) {
                printf(" Context specific\n");
            } else

                if (length>1 && buf[0] == 0x30){

                    int len2;
                    uint8_t *data = der_decode_length(&buf[1], &len2);
                    if (len2+(data - buf) == length){
                        printf(" classified, encapsulates:\n");
                        der_decode_debug(buf, length, level+1);
                    } else {
                        printf(" {classified type}\n");
                    }
                } else {
                    printf(" {classified type}\n");
                }
            }
        } // примитивные классы
        buf += length;
        total_size -= length;
    } while (total_size > 0);
    return (buf - data);
}
int der_decode_(uint8_t * data, int total_size, int level)
{
    uint8_t * buf = data;
    int offset = level*3;
    do { // подряд может следовать несколько полей
        uint32_t type_id, class_id;
        int length;
        uint8_t * ref = buf;
        buf = der_decode_type(buf, &type_id, &class_id);
        buf = der_decode_length(buf, &length);
        total_size-= buf-ref;
        printf("%*s%02x %02x", offset, "", class_id | type_id, length);
        if (class_id & ASN_CLASS_CONSTRUCTIVE)
        { // конструктивно
            printf(" SEQUENCE \n");
            if (length) {
                uint32_t len=0;
                do {
                    len += der_decode_debug(&buf[len], length, level+1);
                } while (length==-1 && buf[len]!=0x00);// переменная длина
                if (length == -1 && buf[len]==0x00)
                    length = len+2;
            }
        } else { // примитивно:
            if (class_id == ASN_CLASS_CONTEXT) {
                switch (type_id){
                case 0x06:
                    printf(" URL \"%-.*s\"\n", length, (char*)buf);
                    break;
                default:
                    printf(" Unknown CONTEXT type\n");
                    break;
                }
            } else
            if (class_id == ASN_CLASS_UNIVERSAL)
            {
                switch (type_id){
                case 0x00: // дошли до конца разборок
                    // вернуться на уровень выше
                    printf(" end-of-block\n");
                    return (buf - data); // разобранный размер
                    break;
                case ASN_TYPE_BOOL:
                    printf(" Boolean: %s\n", *buf?"TRUE": "FLASE");
                    break;
                case ASN_TYPE_NUMBER:
                    {
                        if (length<=8) {
                            printf(" Number: %"PRIu64"\n", der_decode_int64(buf, length));
                        } else {// big number
                            printf(" Number: 0x");
                            for (int i=0;i<length;i++){
                                printf("%02X", buf[i]);
                            }
                            printf("\n");
                        }
                    }
                    break;
                case ASN_TYPE_ENUMERATED:
                    {
                        printf(" Enum: %"PRIu64"\n", der_decode_int64(buf, length));
                    }
                    break;
                case ASN_TYPE_BIT_STRING:// bit string
                    {/*! В первом байте лежит величина сдвига битовой строки,
                         биты выравниваются по старшему
                         например, '11'b кодируется 03:02:06:c0  */
                        printf(" Bits (%d):", ((length-1)<<3)-buf[0]);
                        if (length >= 16) printf("\n");
                        for (int i=1; i<length; i++) {
                            printf(" %02X",buf[i]);
                            if ((i&0xF) == 0x0) printf("\n");
                        }
                        printf("\n");
                    }
                    break;
                case ASN_TYPE_OCTETS:// string
                    {
                        // if (ссылка на объект) то требуется разбор как для структуры
                        // else void* или uint8_t* -- просто бинарные данные
                        int dump = 1;
                        if (length>1 /*&& buf[0] == 0x30*/){
                            int dlen;
                            uint8_t *data = der_decode_length(&buf[1], &dlen);
                            if (dlen+(data - buf) == length){
                                printf(" Octets, encapsulates:\n");
                                der_decode_debug(buf, length, level+1);
                                dump=0;
                            }
                        }
                        if (dump) {
                            printf(" Octets:");
                            for (int i=0; i<length; i++) {
                                printf(" %02X",buf[i]);
                                if ((i&0xF) == 0xF) printf("\n");
                            }
                            printf("\n");
                        }
                    }
                    break;
                case ASN_TYPE_NULL:// null
                    printf(" NULL\n");
                    break;
                case ASN_TYPE_OID:// OID
                    {
                        const char * name = der_oid_get_name(buf, length);
                        if (name!=NULL) printf(" %s", name);
                        der_oid_debug(buf,length);
                    }
                    break;
                case ASN_TYPE_GeneralizedTime:
                    printf(" GMT: %c%c/%c%c/%c%c%c%c %c%c:%c%c:%c%c GMT\n",buf[6],buf[7] ,buf[4],buf[5], buf[0],buf[1],buf[2],buf[3],
                                buf[8],buf[9] ,buf[10],buf[11], buf[12],buf[13]);
                    break;
                case ASN_TYPE_UTCTime:
                    if (length>=12) printf(" UTCTime: %c%c/%c%c/20%c%c %c%c:%c%c:%c%c GMT\n",buf[4],buf[5] ,buf[2],buf[3], buf[0],buf[1],
                                buf[6],buf[7] ,buf[8],buf[9], buf[10],buf[11]);
                    else printf("\n");
                    break;
                case ASN_TYPE_BMPString:
                    {
                        // char* str = der_bmpstring_to_utf8(buf, length);
                        // printf(" %s\n", str);
                        // g_free(str);
                        // wprintf();
                        printf("\n");
                    }
                    break;
                case ASN_TYPE_IA5String:
                case ASN_TYPE_UTF8String:
                case ASN_TYPE_NumericString:
                case ASN_TYPE_PrintableString:
                case ASN_TYPE_TeletexString:// в кодировке cp1251
                    printf(" \"%-.*s\"\n", length, (char*)buf);
                    break;
                default:
                    printf("{unresolved type}\n");
                    break;
                }
            } // class_id == UNIVERSAL
            else
            if (class_id == ASN_CLASS_APPLICATION) {
                printf(" Application specific\n");
#if 0
                switch(type_id)
                {
                case 0x00: // IpAddress
                    printf(" IpAddress: %d.%d.%d.%d\n", buf[0], buf[1], buf[2], buf[3]);
                    break;
                case 0x01: // Counter32
                    printf(" Counter32: %lu\n", (unsigned long)der_decode_int64(buf, length));
                    break;
                case 0x02: // Gauge32
                    printf(" Gauge32: %lu\n", (unsigned long)der_decode_int64(buf, length));
                    break;
                case 0x03: // TimeTicks
                    {
                        uint32_t ticks = der_decode_int64(buf, length);
                        uint32_t TimeTicks = ticks;
                        uint32_t days = ticks / (60*60*24*100);
                        ticks = ticks % (60*60*24*100);
                        uint32_t hours = ticks / (60*60*100);
                        ticks = ticks % (60*60*100);
                        uint32_t mins = ticks / (60*100);
                        ticks = ticks % (60*100);
                        uint32_t sec = ticks / (100);
                        ticks = ticks % (100);
                        printf(" TimeTicks: (%lu) %d days, %d:%02d:%02d.%02d\n",  (unsigned long)TimeTicks, days, hours, mins, sec, ticks);
                    }
                    break;
                case 0x04: // Opaque
                    printf(" Opaque ...\n");
                    break;
                case 0x06: // Counter64
                    printf(" Counter64: %llu\n", der_decode_int64(buf, length));
                    break;
                default:
                    printf("{classified type}\n");
                    break;
                }
#endif
            } else 
            if(class_id == ASN_CLASS_CONTEXT) {
                printf(" Context specific\n");
            } else {

                if (length>1 && buf[0] == 0x30){

                    int len2;
                    uint8_t *data = der_decode_length(&buf[1], &len2);
                    if (len2+(data - buf) == length){
                        printf(" classified, encapsulates:\n");
                        der_decode_debug(buf, length, level+1);
                    } else {
                        printf(" {classified type}\n");
                    }
                } else {
                    printf(" {classified type}\n");
                }
            }
        } // примитивные классы
        buf += length;
        total_size -= length;
    } while (total_size > 0);
    return (buf - data);
}


typedef struct _DerOctets DerOctets;
struct _DerOctets {
    uint8_t* str;
    int len;
};
typedef struct _DerBitString DerBitString;
struct _DerBitString{
    uint8_t* data;
    int bits;
};
typedef struct _TLV TLV;
struct _TLV {
    uint8_t* str;
    int len;
    uint8_t type;
};
typedef struct _DerTemplate DerTemplate;
struct _DerTemplate {
    const char *name;
    unsigned int type;
    const struct _DerTemplate* ref;
    unsigned int flags;
    unsigned short offset;
    unsigned short size;
    const void* default_value;
};
#define DBG 1

#define LAST        (1<<0)
#define OPTIONAL    (1<<1)
#define LIST        (1<<2)
#define SET         (1<<3)
#define ENA         (1<<4)
#define SKIP        (1<<5)
#define CHOICE      (1<<6)
#define SEQ         (1<<7)
#define DEF         (1<<8)
#define MAX_SIZE(n) ((n)<<16)
#define IMPLICIT(n) ((n)<<12)
#define EXPLICIT(n) ((n)<<12)

#define OFFSET(type, member) ((uintptr_t)&((type*)0)->member)

#define ASSERT(cond, errtxt) if (!(cond)) { *error = g_error_new_literal (1, 0, errtxt); goto do_exit; }
#define VAR(type, obj) (*(type*)((uint8_t*)obj + tpl->offset))
#define REF(obj)        ((void*)((uint8_t*)obj + tpl->offset))
#define TYP(obj)        (( TLV*)((uint8_t*)obj + tpl->offset))->type
#define LEN(obj)        (( TLV*)((uint8_t*)obj + tpl->offset))->len

typedef struct _DerObject AlgValue;
struct _DerObject {
    uint8_t* oid;   //!< идентификатор алгоритма
    TLV value;      //!< параметры алгоритма
};
typedef struct _PublicKey PublicKey;
struct _PublicKey {
    AlgValue     alg;
    DerBitString bstr;
};
typedef struct _PrivateKey PrivateKey;
struct _PrivateKey {
    uint32_t version;
    AlgValue  alg;
    DerOctets bstr;
};

struct _RSAPublicKey {
    uint8_t   modulus[2048/8];
    uint32_t  exp;
    uint8_t   padding[60];
};
/*
    p      the first factor, a positive integer
    q      the second factor, a positive integer
    dP     the first factor's CRT exponent, a positive integer
    dQ     the second factor's CRT exponent, a positive integer
    qInv   the (first) CRT coefficient, a positive integer
 */
struct _RSAPrivateKey {
    uint8_t   modulus[2048/8];// p
    uint32_t  exp;
    uint8_t   d[2048/8];// private exp
    uint8_t   p[2048/16];
    uint8_t   q[2048/16];
    uint8_t   dP[1024/168];
    uint8_t   dQ[1024/8];
    uint8_t   qInv[1024/8];
};

static const DerTemplate AlgorithmIdentifier[] = {
    {"algorithm",  ASN_TYPE_OID, NULL, ENA, OFFSET(AlgValue, oid)},
    {"parameters", ASN_TYPE_ANY, NULL, ENA| OPTIONAL | LAST, OFFSET(AlgValue, value), sizeof(TLV)},
};
static const DerTemplate DerPublicKey[] = {
    {"AlgorithmIdentifier", ASN_TYPE_STRUCT, AlgorithmIdentifier, ENA, OFFSET(PublicKey, alg)},
    {"data", ASN_TYPE_BIT_STRING, NULL, ENA | LAST, OFFSET(PublicKey, bstr)}
};
static const DerTemplate DerPrivateKey[] = {
    {"Version", ASN_TYPE_NUMBER, NULL, ENA, OFFSET(PrivateKey, version)},
    {"AlgorithmIdentifier", ASN_TYPE_STRUCT, AlgorithmIdentifier, ENA, OFFSET(PrivateKey, alg)},
    {"data", ASN_TYPE_OCTETS, NULL, ENA | LAST, OFFSET(PrivateKey, bstr)}
};
static const uint8_t RSA_Encryption_oid[] = {0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x01};
uint8_t* der_decode_parse(const uint8_t * data, int total_size, const DerTemplate * tpl,  void* obj, GError ** error)
{
    uint8_t * buf = (uint8_t *)data;
    do {
        int length;
        uint32_t type_id, class_id;
        uint8_t * ref = buf;
        buf = der_decode_type  (buf, &type_id, &class_id);
        buf = der_decode_length(buf, &length);
        total_size-= buf-ref;
        if (class_id & ASN_CLASS_CONSTRUCTIVE){
            if (tpl->ref!=NULL)
                der_decode_parse(buf, length, tpl->ref, REF(obj), error);
        } else
        if (class_id & ASN_CLASS_CONTEXT) {
        } else { // ASN_CLASS_ примитивно
            if (tpl->flags & ENA)
            switch (type_id){
            case ASN_TYPE_BOOL:
                {
                    VAR(bool,obj) = *buf;
                }
                break;
            case ASN_TYPE_ENUMERATED:
            case ASN_TYPE_NUMBER:
                {
                    if (tpl->type == ASN_TYPE_ANY/* big numbers */) {
                        DerOctets * os = REF(obj);
                        os->str = buf;
                    } else
                    if (tpl->size == sizeof(int64_t)){
                        VAR(int64_t, obj) = der_decode_int64(buf, length);
                    } else
                    if (tpl->size >= sizeof(int32_t)) {// большие числа лезут в массив с выравниванием на 32 бита
                        uint8_t *b = buf;
                        uint32_t *d = REF(obj);
                        int i;// = >>2;// слов
                        if (tpl->size>length) {
                            //i = length;
                            i = tpl->size>>2;
                            while (i> length>>2) d[--i] = 0;
                            d[i]=0;
                            if (length&1){
                                d[i] = (uint32_t)b[0];
                                b++;
                            }
                            if (length&2){
                                d[i] = d[i]<<16 | (uint32_t)b[0]<<8 | (uint32_t)b[1];
                                b+=2;
                            }
                        } else {
                            i = tpl->size>>2;// слов
                            b+= length - (i<<2);// выравнивание по правому краю
                        }
                        while (i--) {
                            d[i] = (uint32_t)b[0]<<24 | (uint32_t)b[1]<<16 | (uint32_t)b[2]<<8 | (uint32_t)b[3];
                            b+=4;
                        }
                    } else {
                        VAR(int, obj) = der_decode_int64(buf, length);
                    }
                }
                break;
            case ASN_TYPE_OID:
                {
                    VAR(uint8_t*, obj) = buf;
                }
                break;
            case ASN_TYPE_BMPString:
            case ASN_TYPE_IA5String:
            case ASN_TYPE_UTF8String:
            case ASN_TYPE_NumericString:
            case ASN_TYPE_TeletexString:
            case ASN_TYPE_PrintableString:
                {
                    VAR(char*, obj) = (char*)buf;
                }
                break;
            case ASN_TYPE_OCTETS:
                {
                    DerOctets * os = REF(obj);
                    os->len = length;
                    os->str = buf;
                }
                break;
            case ASN_TYPE_BIT_STRING:
                {
                    DerBitString * bs = REF(obj);
                    bs->bits = ((length-1)<<3) - *buf; // смещение. биты выравниваются по старшему разряду
                    bs->data = &buf[1];
                }
                break;
            case ASN_TYPE_GeneralizedTime:
                {
                    VAR(const char*, obj) = (char*)buf + 2;
                } break;
            case ASN_TYPE_UTCTime:
                {
                    VAR(const char*, obj) = (char*)buf;
                }
                break;
            default:
                break;
            }
            if (tpl->type == ASN_TYPE_ANY) {
                if (tpl->size==sizeof(TLV)) TYP(obj) = type_id;
                if (type_id != ASN_TYPE_OCTETS && type_id != ASN_TYPE_BIT_STRING) LEN(obj) = length;
            }
        }
        tpl++;
        buf += length;
        total_size -= length;
    } while (total_size>=2);
do_exit:
    return buf;
}

#include "rsa.h"
static const uint8_t rsa_key_oid[] = {0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x01,0x01};
static uint8_t * rsa_bignum(uint8_t *data, uint8_t* n, size_t max_len, size_t len) {
    int offs = max_len - len;
    if (offs<0) return NULL;
    if (n==NULL) n = malloc(max_len);
    if (offs>0)
        __builtin_bzero(n, offs);
    __builtin_memcpy(n+offs, data, len);
    return (uint8_t*)n;
}

static void rsa_key_set(RSA_Key *rsa_key, uint8_t *modulus) {
    if (rsa_key->n==NULL) rsa_key->n = malloc(rsa_key->klen>>3);
    __builtin_memcpy(rsa_key->n, modulus, rsa_key->klen>>3);// может BE big int
}
static int pem_get_content(char* content_type, uint8_t *dst, const uint8_t *data, int length) {
    char* s = (char*)data;
    // -----BEGIN PUBLIC KEY-----
    while (s[0]!='\0' && strncmp(s, "-----BEGIN ", 11)) s++;
    if (s[0]=='\0') return -2;
    s+=11;
    const char* name = s;
    while (s[0]!='\0' && strncmp(s, "-----", 5)) s++;
    if (s[0]=='\0') return -2;
    int name_len = s- name;
    if (DBG) printf("PEM section: %-.*s\n", name_len, name);
    s+=5;
    while (isspace(s[0])) s++;
    const char * begin = s;
    // -----END PUBLIC KEY-----
    while (s[0]!='\0' && strncmp(s, "-----END ", 9)) s++;
    const char * end = s;
    if (strncmp(s, name, name_len)==0) 
        s+= name_len;
    if (strncmp(s, "-----", 5)==0) s+=5;
    // while (isspace(s[0])) s++;
    // if (tail) *tail = s;
    if (content_type) {
        memcpy(content_type, name, name_len); 
        content_type[name_len]='\0';
    }
    uint8_t* d = base64_dec(dst, begin, end-begin);// inline
    int len = d - dst;
    return len;
}
uint8_t* der_decode_bignumber(uint8_t *d, uint8_t *bignum, int max_len) {
    fflush(stdout);
    uint32_t type_id, class_id;
    int dlen = 0;
    d = der_decode_type  (d, &type_id, &class_id);
    d = der_decode_length(d, &dlen);
    if (type_id == ASN_TYPE_NUMBER && dlen>=8) 
    {// big number
        if (d[0] == 0 && dlen>0){ dlen--; d++;}
        rsa_bignum(d, bignum, max_len, dlen);
    }
    return d + dlen;
}
uint8_t* der_decode_number(uint8_t *d, int32_t* data) {
    uint32_t type_id, class_id;
    int dlen = 0;
    d = der_decode_type  (d, &type_id, &class_id);
    d = der_decode_length(d, &dlen);
    if (type_id == ASN_TYPE_NUMBER && dlen<=4) {
        int64_t value = der_decode_int64(d, dlen);
        *data = (int32_t)value;
    }
    return d + dlen;
}
void RSA_PrivateKey_init(RSA_PrivateKey* privateKey, int klen){
    uint8_t* data = malloc(klen/8*2+klen/8/2*3);
    privateKey->p = malloc(klen/8);
    privateKey->klen = klen;
    privateKey->q = (void*)(data+ klen/8); 
    privateKey->dP = (void*)(data+(klen/8*2));
    privateKey->dQ = (void*)(data+(klen/8*2+klen/8/2));
    privateKey->qInv = (void*)(data+(klen/8*2+klen/8));
}
static void hex_print(const char* title, uint8_t* d, int len){
    char buf[1024];
    int offs = 0;
    offs+= sprintf(buf+offs, "%s: >", title);
    if (1) for(int i=0; i<len; i++) {
        if ((i%16)==0) 
        offs+=sprintf(buf+offs, "\n  ");
        offs+=sprintf(buf+offs, " %02X", d[i]);
    }
    offs+=sprintf(buf+offs, "\n");
    puts(buf);
}
static void os2ip(mpz_t s, uint8_t*x, int xlen){
    for(int i=0;i<xlen;i++){
        s[xlen-1-i] = mpz_bswap (*(mpz_limb*)x); 
        x+=sizeof(mpz_limb);
    }
}
/*! \brief Загружает секретный и публичный ключи из PEM 
    PEM контейнер содержит в себе и открытый и секретный ключи
 */
int rsa_private_key_from_pem(const uint8_t *data, size_t length, RSA_PrivateKey* privateKey, RSA_Key* Key){
    char content_type[64];
    char buf[1024];
    // uint8_t* tail=NULL;
    uint8_t* dst = malloc((length*3)/4);
    int res = pem_get_content(content_type, dst, data, length);
    if (res>0 && strcmp("PRIVATE KEY", content_type)==0) {
        int dlen = 0;
        uint32_t type_id, class_id;
        data = dst;
        data = der_decode_type  (data, &type_id, &class_id);
        data = der_decode_length(data, &dlen);
        if (DBG) der_decode_debug (data,  dlen, 1);
        if (class_id & ASN_CLASS_CONSTRUCTIVE) {
            PrivateKey pkey = {0};
            bool pkey_oid_valid = false;
            der_decode_parse(data, dlen, DerPrivateKey, &pkey, NULL);
            if (pkey.alg.oid) {// проверка OID типа ключа
                unsigned int len = pkey.alg.oid[-1];
                pkey_oid_valid = sizeof(rsa_key_oid)==len && memcmp(rsa_key_oid, pkey.alg.oid, len)==0;
            }
            if(!pkey_oid_valid){ // ключ не той системы
                fprintf(stderr, "RSA: invalid RSA private key\n");
            } else
            if (pkey.bstr.str){// encapsulates, 
                data = der_decode_type  (pkey.bstr.str, &type_id, &class_id);
                data = der_decode_length(data, &dlen);
                if (class_id & ASN_CLASS_CONSTRUCTIVE) {
                    int klen = privateKey->klen;
                    int32_t value=0;
                    uint8_t* d = (uint8_t*) data;

                    d = der_decode_number(d, &value);
                    if(DBG) printf("Version: %d\n", value);

                    uint8_t * n = malloc(klen>>3);
                    d = der_decode_bignumber(d, n, klen>>3);
                    os2ip(Key->n, n, klen/MPZ_LIMB_BITS);// надо развернуть

                    if(DBG) hex_print("Modulus", n, 32);
                    d = der_decode_number(d, &value);
                    if(DBG) printf("Exponent: 0x%X\n", value);
                    Key->e = value;
                    d = der_decode_bignumber(d, n, 256);
                    if(DBG) hex_print("Private exponent", n, 32);

                    d = der_decode_bignumber(d, n, klen>>4);
                    os2ip(privateKey->p, n, klen/MPZ_LIMB_BITS/2);
                    d = der_decode_bignumber(d, n, klen>>4);
                    os2ip(privateKey->q, n, klen/MPZ_LIMB_BITS/2);
                    d = der_decode_bignumber(d, n, klen>>4);
                    os2ip(privateKey->dP, n, klen/MPZ_LIMB_BITS/2);
                    d = der_decode_bignumber(d, n, klen>>4);
                    os2ip(privateKey->dQ, n, klen/MPZ_LIMB_BITS/2);
                    d = der_decode_bignumber(d, n, klen>>4);
                    os2ip(privateKey->qInv, n, klen/MPZ_LIMB_BITS/2);
                    free(n);
                }
                data+=dlen;
            }
        }
    } else {
        fprintf(stderr, "RSA: found %s section\n", content_type);
    }
    free(dst);
    return res;
}
int rsa_key_from_pem(const uint8_t *data, size_t length, RSA_Key* publicKey)
{
    char content_type[64];
    char buf[1024];
    // uint8_t* tail=NULL;
    uint8_t dst[1024];// = malloc((length*3)/4);
    int res = pem_get_content(content_type, dst, data, length);
    if (res>0 && strcmp("PUBLIC KEY", content_type)==0) {
        int dlen = 0;
        uint32_t type_id, class_id;
        data = dst;
        data = der_decode_type  (data, &type_id, &class_id);
        data = der_decode_length(data, &dlen);
        if (DBG) der_decode_debug (data,  dlen, 1);
        if (class_id & ASN_CLASS_CONSTRUCTIVE) {
            PublicKey pkey = {{0}};
            bool pkey_oid_valid = false;
            der_decode_parse(data, dlen, DerPublicKey, &pkey, NULL);
            if (pkey.alg.oid) {// проверка OID типа ключа
                unsigned int len = pkey.alg.oid[-1];
                pkey_oid_valid = sizeof(rsa_key_oid)==len && memcmp(rsa_key_oid, pkey.alg.oid, len)==0;
            }
            if(!pkey_oid_valid){ // ключ не той системы
                fprintf(stderr, "RSA: invalid RSA public key\n");
            } else
            if (pkey.bstr.data){// encapsulates,
                uint8_t* d = pkey.bstr.data; 
                d = der_decode_type  (d, &type_id, &class_id);
                d = der_decode_length(d, &dlen);
                if (class_id & ASN_CLASS_CONSTRUCTIVE) {
                    int klen = publicKey->klen;
                    int32_t value=0;
                    uint8_t * n = malloc(klen>>3);
                    d = der_decode_bignumber(d, n, klen>>3);
                    os2ip(publicKey->n, n, klen/MPZ_LIMB_BITS);// надо развернуть
                    if(DBG) hex_print("Modulus", n, 32);

                    d = der_decode_number(d, &value);
                    publicKey->e = value; 
                    if(DBG) printf("Exponent: 0x%X\n", value);
                }
            }
        }
        data+=dlen;
    } else {
        fprintf(stderr, "RSA: found %s section\n", content_type);
    }
    // free(dst);
    return res;
}
#if defined(TEST_DER)
// $ gcc -DTEST_DER -o test -I. der.c r3_file.c r3_slist.c r3_slice.c r3_error.c base64.c
// $ gcc -march=native -O3 -DTEST_DER -o test -I. der.c r3_file.c r3_slist.c r3_slice.c r3_error.c base64.c r3_malloc.c r3_string.c rsa.c mpz.c hmac.c sha256_ni.c
// openssl x509 -in file.pem -text -noout
// $ openssl pkey -in pubkey.pem -pubin -text -noout
// $ openssl asn1parse -in file.pem -i
// $ ./test ../bin/bitmain.pub
// проверка цифровой подписи файла
// $ ./test root.key miner.pem miner.pem.sig root.pub 

int main(int argc, char* argv[]){
    if (argc<2) return -1;
    size_t length = 0;
    size_t dlen = 0;
    uint8_t *keys = NULL;
    uint8_t *data = NULL;
    uint8_t *sig = NULL;
    if (g_file_get_contents(argv[1], (char**)&keys, &length, NULL)) {
        int klen = 2048;
        int exp = 0x10001;

        RSA_Key* Key =rsa_key_new(2048);
        RSA_PrivateKey *pKey = rsa_private_key_new(2048);

        int res = rsa_private_key_from_pem(keys, length, pKey, Key);
        if (res<0) return -1;
        if (argc>2) {
            if(!g_file_get_contents(argv[2], (char**)&data, &dlen, NULL)) return -2;
            printf("Signed data '%s' len=%zd\n", argv[2], dlen);
            //mpz_t sign = malloc(klen>>3);
            int xlen = klen/MPZ_LIMB_BITS;
            mpz_limb sign[xlen] MPZ_ALIGN;
            rsa_pkcs_sign(sign, pKey, data, dlen);
            if (1) {
                hex_print("Signature", (uint8_t*)sign, 32);
                res = rsa_pkcs_verify(sign, Key, data, dlen);
                printf("Verify: %s\n", res?"ok":"fail");
            }
        }
        if (argc>3) {
            if(!g_file_get_contents(argv[3], (char**)&sig, &length, NULL)) return -3;
            printf("Sig data '%s' len=%zd\n", argv[3], length);
            hex_print("Signature", (uint8_t*)sig, 32);
            if (1) {
                mpz_t sign = (void*)sig;
                res = rsa_pkcs_verify(sign, Key, data, dlen);
                printf("Verify: %s\n", res?"ok":"fail");
            }
        }
        if (argc>4) {
            uint8_t *key1 = NULL;
            RSA_Key* Key1 =rsa_key_new(2048);
            if(!g_file_get_contents(argv[4], (char**)&key1, &length, NULL)) return -4;
            res = rsa_key_from_pem(key1, length, Key1);
            if (res<0) return -5;
            mpz_t sign = (void*)sig;
            res = rsa_pkcs_verify(sign, Key, data, dlen);
            printf("Verify: %s\n", res?"ok":"fail");
        }
    }
    return 0; 
}
#endif