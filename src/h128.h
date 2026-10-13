/*! \file h128.h — 128-bit content hash for docID / tensor integrity
 *
 *  Default: FNV-1a-fast style (Anatoly / MWC128), memory buffer only.
 *  Implementation pointer may be swapped at runtime (tests / GPU path).
 *
 *  Refs:
 *    https://github.com/AnatolyGeorgievski/MWC128/blob/main/test/fnv1a.cpp
 *    https://github.com/AnatolyGeorgievski/MWC128/blob/main/PRNG_hash.md
 *    RFC 9923 FNV Non-Cryptographic Hash Algorithm
 *
 *  SMHasher3 notes (PRNG_hash.md / fnv1a.cpp): FNV1a-fast + MUM mix
 *  improves avalanche vs classic FNV-1a; not cryptographic.
 */
#ifndef H128_H
#define H128_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 128-bit digest as two LE words or 16 raw bytes */
typedef struct h128 {
	uint64_t lo;
	uint64_t hi;
} h128_t;

/** Hash memory buffer → out (16 bytes). Never reads past len. */
typedef void (*h128_fn)(const void *buf, size_t len, h128_t *out);

/** Active implementation (default: h128_fnv1a_fast). */
extern h128_fn h128;

/** FNV-1a-fast 128-bit (seed 0). Replace via h128 = other_fn. */
void h128_fnv1a_fast(const void *buf, size_t len, h128_t *out);

/** Hex lowercase into dst[33] (32 hex + NUL). */
void h128_hex(const h128_t *h, char dst[33]);

#ifdef __cplusplus
}
#endif
#endif /* H128_H */
