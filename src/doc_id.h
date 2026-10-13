/* SPDX-License-Identifier: (GPL-2.0 OR MIT)
 * doc_id.h — document identity: uri-template quark + SDNV + H128 (+ optional UUID)
 *
 * Not stored in network registry (pool/boards). Used later by MCP resources /
 * tensor/doc transfer. Hash via project h128() when linked.
 */
#ifndef DOC_ID_H
#define DOC_ID_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* GQuark is uint32_t in R3; avoid forcing glib.h if not needed */
typedef uint32_t doc_quark_t;

typedef struct doc_id {
	doc_quark_t tmpl;     /* 0 = no template / raw path */
	uint64_t    sdnv;     /* packed indices; 0 if none */
	uint8_t     h128[16]; /* content or name hash; zero = unset */
	uint8_t     uuid[16]; /* optional; zero = unset */
} doc_id_t;

static inline void doc_id_clear(doc_id_t *d)
{
	if (d)
		__builtin_memset(d, 0, sizeof *d);
}

static inline int doc_id_h128_is_set(const doc_id_t *d)
{
	if (!d) return 0;
	for (int i = 0; i < 16; i++)
		if (d->h128[i]) return 1;
	return 0;
}

static inline int doc_id_uuid_is_set(const doc_id_t *d)
{
	if (!d) return 0;
	for (int i = 0; i < 16; i++)
		if (d->uuid[i]) return 1;
	return 0;
}

/** Fill h128 from buffer. Links h128() from h128.c when available. */
void doc_id_hash_buf(doc_id_t *out, const void *buf, size_t len);

/** Optional: set tmpl quark from static template string (needs r3_quark). */
void doc_id_set_template(doc_id_t *out, const char *tmpl_static);

/**
 * Parse path/uri into tmpl+sdnv if pattern matches known templates later.
 * For now: clears id and leaves tmpl=0 (raw); caller may hash path bytes.
 */
void doc_id_from_path(doc_id_t *out, const char *path_or_uri);

#ifdef __cplusplus
}
#endif
#endif /* DOC_ID_H */
