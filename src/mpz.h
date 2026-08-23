#ifndef MPZ_H
#define MPZ_H
/*! \ingroup _mpz Операции с большими целыми числами

    **Концепция** 
    Большие числа разбиты на слова `mpz_uint` размером 32 или 64 бит.
    Сгруппированы в _лимбы_ - вектора. Некоторые операции могут выполняться в лимбах.
    \{
 */
#include <inttypes.h>

#define MPZ_ALIGN __attribute__((aligned(16)))

#if defined(__x86_64__)
#define MPZ_UINT_BITS 64
typedef uint64_t mpz_uint;
typedef unsigned __int128 mpz_uint2;
typedef  int64_t mpz_int;
typedef __int128 mpz_int2;
typedef uint64_t mpz_limb __attribute__((__vector_size__(8)));  // элемент данных, каждый лимб состоит из 2^N целых чисел
typedef  char  v8qi  __attribute__((__vector_size__(8)));

// менять местами байты надо только в Little-Endian
#define mpz_bswap(x) (mpz_limb)__builtin_shuffle((v8qi)(x),(v8qi){7,6,5,4, 3,2,1,0})
//#define mpz_bswap(x) __builtin_bswap64(x)
#define MPZ_ZERO    (mpz_limb){0}
#define MPZ_LIMB(x) (mpz_limb){(x)}
#define MPZ_EQ(x,y) (((x)==(y))[0])
#define MPZ_GT(x,y) (((x)> (y))[0])
#else//if defined(__i386__) defined(__arm__)
#define MPZ_UINT_BITS 32

typedef uint32_t mpz_uint;  // целый тип данных
typedef uint64_t mpz_uint2; // целый тип данных
typedef  int32_t mpz_int;   // целый со знаком
typedef  int64_t mpz_int2;  // целый со знаком
typedef uint32_t mpz_limb __attribute__((__vector_size__(4)));  // элемент данных, каждый лимб состоит из 2^N целых чисел
typedef  char  v4qi  __attribute__((__vector_size__(4)));
#define mpz_bswap(x) (mpz_limb)__builtin_shuffle((v4qi)(x),(v4qi){3,2,1,0})
// преобразование лимба в целый тип
#define MPZ_LIMB(x) (mpz_limb){x}
// ноль лимбический
#define MPZ_ZERO (mpz_limb){0}
#define MPZ_EQ(x,y)  (((x)==(y))[0])
#define MPZ_GT(x,y)  (((x)>(y))[0])
#endif
typedef mpz_limb* mpz_t;

#define MPZ_LIMB_BITS (sizeof(mpz_limb)<<3)

/*! \brief сравнение больших целых чисел, a==b
    \param a большое целое число
    \param b большое целое число
    \return 0- если числа не равны, 1- если числа равны
 */
static inline int mpz_equ(const mpz_t a, const mpz_t b, int n)
{
    int i;
    for (i=n-1;i>=0;i--) {
        if(MPZ_EQ(a[i],b[i])==0) return 0;
    }
    return 1;
}

/*! \brief сравнение больших целых чисел, a<=b
 * \param a большое целое число
 * \param b большое целое число
 * \return 0- если числа не равны, 1- если числа равны
 */
static inline int mpz_ge(const mpz_t a, const mpz_t b, int n)
{
    int i;
    for (i=n-1;i>0;i--)
        if(MPZ_EQ(b[i],a[i])==0) break;
    return MPZ_GT(b[i],a[i])==0;
}

void mpz_to_octets(mpz_t s, mpz_t x, int xlen);
/*! \brief очистить большое целое число в ноль
    \param x - большое целое число, возвращается ноль
    \param xlen - разрядность числа в лимбах (xlen*MPZ_BITS)
 */
static inline void mpz_clr(mpz_t x, int n)
{
    for(int i=0; i<n; i++)
        x[i] = MPZ_ZERO;
}
/*! \brief побитовое исключающее или двух больших целых чисел `x = x ^ y`
    \param x - большое целое число, возвращается результат операции
    \param y
    \param xlen - разрядность чисел x,y в лимбах (xlen*MPZ_BITS)
 */
static inline void mpz_xor(mpz_t  x, const mpz_t  y, int xlen) {
    for(int i=0; i<xlen; i++)
        x[i] ^= y[i];
}
/*! \brief копирование больших целых чисел, x := y
    \param x - большое целое число, возвращается результат операции
    \param y
    \param xlen - разрядность чисел x,y в лимбах (xlen*MPZ_BITS)
 */
static inline void mpz_mov(mpz_t  x, const mpz_t  y, int xlen) {
    for(int i=0; i<xlen; i++) 
        x[i] = y[i];
}
/*! \brief тестирование бита в большом целом числе
    \param x - большое целое число
    \param bit - номер бита
    \return 0, если бит не установлен.
 */
static inline int mpz_bit_test(mpz_t x, int bit) {
    return (((mpz_uint*)x)[bit/MPZ_UINT_BITS] & (1ULL<<(bit%MPZ_UINT_BITS)))!=0;
}
void mpz_mod(mpz_t x, int xlen, mpz_t const p, int plen);
void mpz_mul(mpz_t x, mpz_t a, mpz_t b, int alen);
void mpz_sqrm(mpz_t r, mpz_t a, mpz_t const p, int alen);
void mpz_mulm(mpz_t r, mpz_t a, mpz_t b, mpz_t const p, int alen);
void mpz_powm_ui(mpz_t r, mpz_t x, mpz_uint e, mpz_t const p, int plen);
void mpz_powm(mpz_t r, mpz_t x, mpz_t y, mpz_t const p, int plen);

//mpz_uint mpz_shl(mpz_t x, int n, int xlen);
mpz_uint mpz_add(mpz_t r, mpz_t a, int alen);
mpz_int  mpz_sub(mpz_t r, mpz_t a, int alen);
//mpz_limb mpz_mul_ui(mpz_t r, mpz_t a, mpz_limb b, int alen);
//mpz_limb mpz_mac_ui(mpz_t r, mpz_t a, mpz_limb b, int alen);
//!\}
#endif // MPZ_H
