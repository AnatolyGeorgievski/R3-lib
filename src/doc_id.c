/* SPDX-License-Identifier: (GPL-2.0 OR MIT) */
#include "doc_id.h"

__attribute__((weak)) void h128(const void *data, size_t len, uint8_t out[16]);
__attribute__((weak)) unsigned int g_quark_from_static_string(const char *s);

void doc_id_hash_buf(doc_id_t *out, const void *buf, size_t len)
{
	if (!out) return;
	__builtin_memset(out->h128, 0, 16);
	if (!buf || !len) return;
	if (h128)
		h128(buf, len, out->h128);
}

void doc_id_set_template(doc_id_t *out, const char *tmpl_static)
{
	if (!out) return;
	out->tmpl = 0;
	if (tmpl_static && g_quark_from_static_string)
		out->tmpl = (doc_quark_t)g_quark_from_static_string(tmpl_static);
}

void doc_id_from_path(doc_id_t *out, const char *path_or_uri)
{
	doc_id_clear(out);
	if (!path_or_uri || !path_or_uri[0]) return;
	/* Phase 0: identity = hash of path string; template binding later */
	doc_id_hash_buf(out, path_or_uri, __builtin_strlen(path_or_uri));
}
