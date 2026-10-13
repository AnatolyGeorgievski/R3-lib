/*! \defgroup _mpz Операции с большими целыми числами


-Wa,-aglhmns="./lst/$(@F).lst"
-S -o -
    \{
 */
#include "mpz.h"
#include <stdio.h>
/*! \brief I2OS и OS2I преобразование целого в строковый тип и обратно,

    все байты меняются местами, запись от младшего байта к старшему
    Преобразование может происходить с замещением числа, по тому же адресу (s == x)
    \param s - результат обратной записи числа, выровнено на лимб MPZ_BITS
    \param x - большое целое число которое следует вывернуть
    \param xlen - разрядность большого целого числа в лимбах (xlen* MPZ_BITS)

 */
void mpz_to_octets(mpz_t s, mpz_t x, int xlen)
{
    int i;
    if (s != x) {
        for(i=0;i<xlen;i++){
            s[xlen-1-i] = mpz_bswap (x[i]);
        }
    } else {
        for(i=0;i<(xlen>>1);i++){
            mpz_limb t   = x[xlen-1-i];
            x[xlen-1-i] = mpz_bswap (x[i]);
            x[i] = mpz_bswap (t);
        }
        if (xlen&1) {
            x[i] = mpz_bswap (x[i]);
        }
    }
}
/*! Базовые операции для MPZ
 */
// при вычислении инверсии можно сделать иначе -(v):0 или используется ~(v):~0
#if defined(__x86_64__)
static inline
uint64_t INVL(mpz_limb v)
{
    register uint64_t b = (v[0]);
    return ((unsigned __int128)(-b)<<64)/b;
}
#elif defined(__i386__)
static inline
mpz_uint INVL(mpz_limb v)
{
    register uint32_t b = (v[0]);
    return ((unsigned __int64)(-b)<<32)/b;
}
#else // если определено деление
static inline
uint32_t INVL(mpz_limb v)
{
    register uint32_t b = (v[0]);
    register uint64_t a = (uint64_t)(-b)<<32;
	return a/b;
}
#endif

#if defined(__x86_64__)

static inline void MULH(mpz_t r, mpz_t a, uint64_t b)
{
    __asm ("mulq %3"
         :"=a"(b),"=d"((*r))
         :"0"(b),"g"((*a))
         :"cc" );
}
#elif defined(__i386__)
static inline void MULH(mpz_t r, mpz_t a, uint32_t b)
{
    __asm ("mull %3"
         :"=a"(b),"=d"((*r))
         :"0"(b),"g"((*a))
         :"cc" );
}
#elif defined(__aarch64__)
/* 🦋 Зона чувствительности: старшая половина произведения уходит в RSA
 * и дальше во все проверки подписи. Лимб здесь 32 бита. Прежний umulh
 * был 64×64 и терял старшие 32 бита 32×32. Сейчас пишется только (*r)[0].
 * Ветки x86_64 и __arm__ не менялись.
 */
static inline void MULH(mpz_t r, mpz_t a, uint32_t b)
{
    uint64_t prod = (uint64_t)b * (uint32_t)(*a)[0];
    (*r)[0] = (uint32_t)(prod >> 32);
}
#elif defined(__arm__)
static inline
void MULH(mpz_t r, mpz_t a, uint32_t b)
{
    register uint32_t lo;
    asm ("umull%? %[lo],%[hi], %[a],%[b]"
         :[lo]"=&r"(lo),[hi]"=&r"(*r)
         :[b]"r"(b),[a]"r"(*a)
         : );
}
#else
static inline
void MULH(uint32_t* r, uint32_t*a, uint32_t b)
{
	*r = ((uint64_t)b * (*a))>>32;
}
#endif

#if defined(__x86_64__)
static inline void SQR(mpz_limb a, mpz_t r, mpz_t d)
{
    register uint64_t lo, hi;
    __asm ("mulq %2"
         :"=a"(lo),"=&d"(hi)
         :"0"(a[0])
         :"cc" );
    (*r)[0] = lo, (*d)[0] = hi;
}
#elif defined(__i386__)
static inline void SQR(mpz_limb a, mpz_t r, mpz_t d)
{
    register uint32_t lo, hi;
    __asm ("mull %2"
         :"=a"(lo),"=&d"(hi)
         :"0"(a[0])
         :"cc" );
    (*r)[0] = lo, (*d)[0] = hi;
}
#elif defined(__aarch64__)
/* 🦋 Та же зона: квадрат лимба кормит модульное возведение в степень.
 * Прежний mul/umulh писал 64 бита в 32-битный лимб. Низ и верх 32×32
 * ложатся в (*r)[0] и (*d)[0]. Другие ветки не трогались.
 */
static inline void SQR(mpz_limb a, mpz_t r, mpz_t d)
{
    uint64_t prod = (uint64_t)(uint32_t)a[0] * (uint32_t)a[0];
    (*r)[0] = (uint32_t)prod;
    (*d)[0] = (uint32_t)(prod >> 32);
}
#elif defined(__arm__)
static inline void SQR(mpz_limb a, mpz_t r, mpz_t d)
{
    register uint32_t lo, hi;
    __asm ("umull%? %[lo],%[hi],%[a],%[a]"
         :[lo]"=&r"(lo),[hi]"=&r"(hi)
         :[a]"r"(a[0])
         : );
    (*r)[0] = lo, (*d)[0] = hi;
}
#endif

/*! \brief Вычитание больших числе с переносом 
	\return перенос от старшего разряда, положительное число 0 или 1
 */
mpz_int mpz_sub(mpz_t a, const mpz_t b, int n)
{
	mpz_int cy=0;
	for (int i=0; i<n; i++) {
		mpz_int2 ac = (mpz_uint2)(*a)[i] - (mpz_uint2)(*b)[i] + cy;
		(*a)[i] = ac;
		cy = ac>>MPZ_UINT_BITS;
	}
	return cy;
}
/*! \brief Сложение больших чисел с переносом 
 */
mpz_uint mpz_add(mpz_t a, const mpz_t b, int n)
{
	mpz_uint cy=0;
	for (int i=0; i<n; i++) {
		mpz_int2 ac = (mpz_uint2)(*a)[i] + (mpz_uint2)(*b)[i] + cy;
		(*a)[i] = ac;
		cy = ac>>MPZ_UINT_BITS;
	}
	return cy;
}
/*! \brief Модульное умножение большого числа на скаляр
 */
static inline mpz_limb mpz_mul_ui(mpz_t r,  const mpz_t b, mpz_limb a, int n)
{
	mpz_uint cy=0;
	for (int i=0; i<n; i++) {
		mpz_uint2 ac = (mpz_uint2)a[0]*(*b)[i] + cy;
		(*r)[i] = ac;
		cy = ac>>MPZ_UINT_BITS;
	}
	return (mpz_limb){cy};
}
/*! \brief Модульное умножение большого числа на скаляр, результат суммируется
	\return перенос - старшие разряды числа, 64 бита
 */
static inline mpz_limb mpz_mac_ui(mpz_t r,  const mpz_t b, mpz_limb a, int n)
{
	mpz_uint cy=0;
	for (int i=0; i<n; i++) {
		mpz_uint2 ac = (mpz_uint2)a[0]*(*b)[i] + (mpz_uint2)(*r)[i] + cy;
		(*r)[i] = ac;
		cy = ac>>MPZ_UINT_BITS;
	}
	return (mpz_limb){cy};
}

#ifdef DEBUG_MPZ
unsigned int count_sub=0;
unsigned int count_add=0;
unsigned int count_err=0;
void __attribute__((destructor)) count_fini()
{
    printf("count sub: %d\n", count_sub);
    printf("count add: %d\n", count_add);
    printf("count err: %d\n", count_err);
}
#endif
/*! \brief быстрое редуцирование x = x mod p

    Используется упрощение, что модуль числа всегда выровнен на MPZ_BITS, например 1024 без остатка делится на 64
    \param xn - переполнение числа x
    \param p -prime
    \param xlen - число слайсов большого числа p и x
 */
void mpz_mod(mpz_t x, int xlen, const mpz_t p, int plen)
{
    // инициализация для p вычисляем обратное число 1/p
    //mpz_uint inv;// = ((~0x0ULL))/p[plen-1];
    mpz_uint inv = INVL(p[plen-1]);// заменить деление на умножение и сдвиг
//    uint64_t r = inv;
//    uint32_t r0 = (r*p[plen-1][0]) >>32;
//    printf("inv =0x%08X 0x%08X 0x%08X\n", inv, ~r0, p[plen-1][0]);
    //результат деления всегда больше 2^32;
    mpz_limb x1[plen] MPZ_ALIGN;
    while (xlen>plen){
        if (mpz_ge(&x[xlen-plen],p, plen)) mpz_sub(&x[xlen-plen], p, plen);
        mpz_limb q;// = (x[xlen-1]*inv)>>MPZ_BITS;
        MULH(&q, &x[xlen-1], inv);
        q+=x[xlen-1];// x[xlen-1]<p[plen-1]!!!!
        q = mpz_mul_ui(x1, p, q, plen);
        int cy;//
		q = x[xlen-1] - q;
		cy = q[0];
		cy+= mpz_sub(&x[xlen-plen-1], x1, plen);
        if (cy < 0) {
            cy+= mpz_add(&x[xlen-plen-1], p, plen);
            if (cy) {
                cy+= mpz_add(&x[xlen-plen-1], p, plen);
#ifdef DEBUG_MPZ
                count_add++;
#endif
            }
        } else
        if (cy) {
            cy+= mpz_sub(&x[xlen-plen-1], p, plen);
            if (cy) {
                cy+= mpz_sub(&x[xlen-plen-1], p, plen);
#ifdef DEBUG_MPZ
            count_sub++;
#endif
            }
        }
        x[xlen-1] = MPZ_ZERO; // MPZ_LIMB(cy);
#ifdef DEBUG_MPZ
        if (cy) {
                printf("ACHTUNG x=%d!", x[xlen-1][0]);
                count_err++;
        }
#endif
        xlen--;
    }
    if (mpz_ge(x,p, plen)) mpz_sub(x, p, plen);
}
/*! \brief умножение больших целых чисел в столбик x = a * b

    \param x - результат умножения, разрядность х равна 2*alen*MPZ_BITS
    \param a
    \param b
    \param alen - разрядность a и b в лимбических единицах (alen*MPZ_BITS)
 */
void mpz_mul(mpz_t x, mpz_t a, mpz_t b, int alen) 
{
    mpz_clr(x, alen<<1);
    for (int i=0; i< alen; i++)
        x[alen+i] = mpz_mac_ui(&x[i], a, b[i], alen);
}
/* \brief сдвиг большого целого числа влево на n-бит
    \param x - возвращает результат сдвига
    \param n - величина сдвига, бит
    \param xlen разрядность в лимбах (xlen*MPZ_LIMBS_BITS)
 */

/*! \brief возведение в квадрат большого целого числа, r=a^2
    \param r - возвращает результат операции
    \param a - большое целое число
    \param alen разрядность в лимбах (xlen*MPZ_LIMB_BITS)
 */
void mpz_sqr(mpz_t r, mpz_t a, int alen)
{
    mpz_limb   x[(alen<<1)-2] MPZ_ALIGN;
    mpz_clr(x,(alen<<1)-2);
    int i;
    for (i=0; i< alen; i++){
        SQR(a[i], /*a[i], */&r[2*i], &r[2*i+1]); // квадрат числа
    }
    for (i=0; i< alen-1; i++){
        x[i+ alen-1] = mpz_mac_ui(&x[2*i+0], &a[i+1], a[i], alen-i-1);
    }
    mpz_uint cy = mpz_add(&x[0], &x[0], 2*alen-2);
    cy+=mpz_add(&r[1], &x[0], (alen<<1)-2);
    r[2*alen - 1]+= MPZ_LIMB(cy);
}

/*! \brief возведение в квадрат большого целого числа по модулю, r = a^2 mod p
    \param r возвращает результат
    \param a число возводим в квадрат
    \param p - модуль
    \param alen - разрядность чисел в лимбах (alen * MPZ_BITS)
 */
void mpz_sqrm(mpz_t r, mpz_t a, mpz_t const p, int alen)
{
    mpz_limb x[alen<<1] MPZ_ALIGN;
    //mpz_mul(x, a, a, alen);
    mpz_sqr(x, a, alen);
    mpz_mod(x, alen<<1, p, alen);
    mpz_mov(r, x, alen);
}

/*! \brief умножение больших целых чисел по модулю, r = a*b mod p
    \param r - результат операции
    \param a
    \param b
    \param p - модуль
    \brief alen - разрядность чисел r,a,b в лимбах (alen * MPZ_BITS)
 */
void mpz_mulm(mpz_t r, mpz_t a, mpz_t b, mpz_t const p, int alen)
{
    mpz_limb   x[alen<<1] MPZ_ALIGN;
    mpz_mul(x, a, b, alen);
    mpz_mod(x, alen<<1, p, alen);
    mpz_mov(r, x, alen);
}
/*! \brief возведение большого целого числа в степень по модулю, r = x^e mod p
    \param r - результат операции
    \param x
    \param e - экспонента, целое число
    \param p - модуль
    \param plen - разрядность чисел p,x,r в лимбах (plen* MPS_BITS)
 */
void mpz_powm_ui_(mpz_t r, mpz_t x, mpz_uint e, mpz_t const p, int plen)
{
    mpz_limb s[plen] MPZ_ALIGN;
    mpz_mov(s, x, plen);

    if ((e&1)!=0) {
        mpz_mov(r, s, plen);
    } else {
        mpz_clr(r, plen);
        r[0]=MPZ_LIMB(1);
    }
    while ((e>>=1)!=0){
        mpz_sqrm(s, s, p, plen);
        if ((e&1)!=0) {
            mpz_mulm(r, r, s, p, plen);
        }
    }
}
/*! Вариант возведения в степень слева направо */
void mpz_powm_ui(mpz_t r, mpz_t x, mpz_uint e, mpz_t const p, int plen)
{
    mpz_limb s[plen] MPZ_ALIGN;
    mpz_mov(s, x, plen);
#if (MPZ_UINT_BITS==64)
    int i = (sizeof(e)<<3) - __builtin_clzll(e);
#else
    int i = (sizeof(e)<<3) - __builtin_clz(e);
#endif

    mpz_mov(r, s, plen);
    for (i=i-2;i>=0; i--){
        mpz_sqrm(r, r, p, plen);
        if ((e&(1<<i))!=0) {
            mpz_mulm(r, r, s, p, plen);
        }
    }
}

/*! \brief возведение в степень большого целого числа по модулю, r = x^y mod p

Right-to-left binary algorithm
    \param r - результат операции
    \param x
    \param y - экспонента, большое целое число разрядностью (plen* MPS_BITS)
    \param p - модуль
    \param plen - разрядность чисел p,x,y,r в лимбах (plen* MPS_BITS)
 */
// Left-to-right binary algorithm
void mpz_powm_lr(mpz_t r, mpz_t x, mpz_t y, mpz_t const p, int plen)
{
    mpz_limb s[plen] MPZ_ALIGN;
    mpz_mov(s, x, plen);

    int i;
    for (i=plen*MPZ_LIMB_BITS-1; i>=0; i--){
        if (mpz_bit_test(y,i)) break;
    }
    if (i<0) {
        mpz_clr(r, plen);
        r[0]=MPZ_LIMB(1);
    } else {
        mpz_mov(r, s, plen);
        for (i=i-1; i>=0;i--){
            mpz_sqrm(r, r, p, plen);
            //mpz_mulm(s, s, s, p, plen);
            if (mpz_bit_test(y,i)) {
                mpz_mulm(r, r, s, p, plen);
            }
        }
    }
}
// Right-to-left binary algorithm
void mpz_powm(mpz_t r, mpz_t x, mpz_t y, mpz_t const p, int plen)
{
    mpz_limb s[plen] MPZ_ALIGN;
    mpz_mov(s, x, plen);

    if (mpz_bit_test(y,0)) {
        mpz_mov(r, s, plen);
    } else {
        mpz_clr(r, plen);// единица?
        printf("CLR!!!\n");
    }
    int i;
    for (i=1; i<plen*MPZ_LIMB_BITS; i++){
        mpz_sqrm(s, s, p, plen);
        //mpz_mulm(s, s, s, p, plen);
        if (mpz_bit_test(y,i)) {
            mpz_mulm(r, r, s, p, plen);
        }
    }
}
#if 0
// Algorithm 3 Montgomery ladder (работает) проверить ноль и единицу
void mpz_powm_m(mpz_t r, mpz_t x, mpz_t y, mpz_t const p, int plen)
{
    mpz_limb s[plen] MPZ_ALIGN;
    mpz_mov(s, x, plen);
    int i;
    for (i=plen*MPZ_LIMB_BITS-1; i>=0; i--){
        if (mpz_bit_test(y,i)) break;
    }
    if (i<0) {
        mpz_clr(r, plen);
        r[0]=MPZ_LIMB(1);
    } else {
        mpz_mov(r, s, plen);
        mpz_sqrm(s, s, p, plen);
    for (i=i-1;i>=0; i--){
        //mpz_mulm(s, s, s, p, plen);
        if (mpz_bit_test(y,i)) {
            mpz_mulm(r, r, s, p, plen);
            mpz_sqrm(s, s, p, plen);
        } else {
            mpz_mulm(s, s, r, p, plen);
            mpz_sqrm(r, r, p, plen);
        }
    }
    }
}
// Algorithm 4 Joye double-and-add (работает)
void mpz_powm_j(mpz_t r, mpz_t x, mpz_t y, mpz_t const p, int plen)
{
    mpz_limb s[plen] MPZ_ALIGN;
    mpz_mov(s, x, plen);

    mpz_clr(r, plen);
    r[0]=MPZ_LIMB(1);

    int i;
    for (i=0; i<plen*MPZ_LIMB_BITS; i++){
        //mpz_mulm(s, s, s, p, plen);
        if (mpz_bit_test(y,i)) {
            mpz_sqrm(r, r, p, plen);
            mpz_mulm(r, r, s, p, plen);
        } else {
            mpz_sqrm(s, s, p, plen);
            mpz_mulm(s, s, r, p, plen);
        }
    }
}
 
#endif // 0
//! \}
