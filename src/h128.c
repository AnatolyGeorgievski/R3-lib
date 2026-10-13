/*! \file h128.c
 *
 *  FNV-1a-fast → 128-bit digest from an in-memory buffer only.
 *  Algorithm adapted from Anatoly Georgievski MWC128 / fnv1a.cpp
 *  (FNV1a_fast + MUM fold; dual 64-bit lanes → 128-bit out).
 *
 *  https://github.com/AnatolyGeorgievski/MWC128/blob/main/test/fnv1a.cpp
 *  https://github.com/AnatolyGeorgievski/MWC128/blob/main/PRNG_hash.md
 *
 *  Characteristics (author tests / SMHasher3 family): non-crypto,
 *  good avalanche with MUM mix; parallel-friendly 8-byte steps.
 *  Suitable for docID content tag and local tensor cache keys.
 */
#include "h128.h"

/* FNV offset basis (64) and primes chosen as in fnv1a.cpp (C2 / C16 / C32 / C64) */
#define FNV_C1   UINT64_C(0xcbf29ce484222325)
#define FNV_C2   UINT64_C(0x99e4d4b2e459691d) /* ~62/32 form */
#define FNV_C16  UINT64_C(0xcf8e683fca0566a1)
#define FNV_C32  UINT64_C(0xaa13d9513f6eb141)
#define FNV_C64  UINT64_C(0x7fea083ccc96f281)
#define FNV_MC   UINT64_C(0xa3b195354a39b70d)

static inline uint64_t h128_mum(uint64_t a, uint64_t b)
{
#if defined(__SIZEOF_INT128__)
	__uint128_t p = (__uint128_t)a * b;
	return (uint64_t)p ^ (uint64_t)(p >> 64);
#else
	/* portable 64x64→128 fold */
	uint64_t a_lo = (uint32_t)a, a_hi = a >> 32;
	uint64_t b_lo = (uint32_t)b, b_hi = b >> 32;
	uint64_t p0 = a_lo * b_lo;
	uint64_t p1 = a_lo * b_hi;
	uint64_t p2 = a_hi * b_lo;
	uint64_t p3 = a_hi * b_hi;
	uint64_t mid = (p0 >> 32) + (uint32_t)p1 + (uint32_t)p2;
	uint64_t hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
	uint64_t lo = (mid << 32) | (uint32_t)p0;
	return lo ^ hi;
#endif
}

static inline uint64_t h128_load64_le(const uint8_t *p)
{
	uint64_t v;
	__builtin_memcpy(&v, p, 8);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
	v = __builtin_bswap64(v);
#endif
	return v;
}

void h128_fnv1a_fast(const void *buf, size_t len, h128_t *out)
{
	const uint8_t *data = (const uint8_t *)buf;
	uint64_t h0 = h128_mum(FNV_C1, FNV_C2);
	uint64_t h1 = h128_mum(FNV_C1 ^ UINT64_C(0x9e3779b97f4a7c15), FNV_C2);

	if (len >= 32) {
		uint64_t a = 0, b = 0, c = 0, d = 0;
		while (len >= 32) {
			a = h128_mum(a ^ h128_load64_le(data + 0), FNV_C64);
			b = h128_mum(b ^ h128_load64_le(data + 8), FNV_C64);
			c = h128_mum(c ^ h128_load64_le(data + 16), FNV_C64);
			d = h128_mum(d ^ h128_load64_le(data + 24), FNV_C64);
			data += 32;
			len -= 32;
		}
		h0 = c ^ h128_mum(h0 ^ a, FNV_C32);
		h1 = d ^ h128_mum(h1 ^ b, FNV_C32);
		h0 = h1 ^ h128_mum(h0, FNV_C16);
		h1 = h128_mum(h1, FNV_C16);
	}

	while (len >= 8) {
		uint64_t w = h128_load64_le(data);
		h0 = h128_mum(h0 ^ w, FNV_C16);
		h1 = h128_mum(h1 ^ (w >> 17 | w << 47), FNV_C16);
		data += 8;
		len -= 8;
	}
	while (len--) {
		h0 = h128_mum(h0 ^ *data, FNV_C2);
		h1 = h128_mum(h1 ^ (*data + 1u), FNV_C2);
		data++;
	}

	h0 = h128_mum(h0 ^ (h0 >> 32), FNV_MC);
	h1 = h128_mum(h1 ^ (h1 >> 32), FNV_MC);
	out->lo = h0;
	out->hi = h1;
}

h128_fn h128 = h128_fnv1a_fast;

void h128_hex(const h128_t *h, char dst[33])
{
	static const char hx[] = "0123456789abcdef";
	uint8_t b[16];
	__builtin_memcpy(b, &h->lo, 8);
	__builtin_memcpy(b + 8, &h->hi, 8);
	for (int i = 0; i < 16; i++) {
		dst[i * 2] = hx[b[i] >> 4];
		dst[i * 2 + 1] = hx[b[i] & 15];
	}
	dst[32] = 0;
}

#ifdef TEST_H128
#include <stdio.h>
#include <string.h>
int main(void)
{
	h128_t h;
	char hx[33];
	const char *s = "hello";
	h128(s, 5, &h);
	h128_hex(&h, hx);
	printf("h128(\"hello\") = %s\n", hx);
	h128("", 0, &h);
	h128_hex(&h, hx);
	printf("h128(\"\")      = %s\n", hx);
	return 0;
}
#endif
