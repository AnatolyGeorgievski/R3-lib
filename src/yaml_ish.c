/*! \file yaml_ish.c — applet buffer → CLI highlight / MCP JSON
 *
 *  Rules: R3_YAML_ISH.md
 *  Does not replace yaml.c (full document parse).
 *
 *  Build host:
 *    gcc -DTEST_YAML_ISH -o test_yaml_ish yaml_ish.c -I.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#ifndef YAML_ISH_STANDALONE
#include "glib.h"
#else
/* minimal stubs for TEST_YAML_ISH without glib */
typedef struct { char *str; size_t len; size_t allocated_len; } GString;
static GString *g_string_sized_new(size_t s)
{
	GString *g = calloc(1, sizeof *g);
	g->allocated_len = s ? s : 256;
	g->str = calloc(1, g->allocated_len);
	return g;
}
static void g_string_append_c(GString *g, char c)
{
	if (g->len + 2 > g->allocated_len) {
		g->allocated_len *= 2;
		g->str = realloc(g->str, g->allocated_len);
	}
	g->str[g->len++] = c;
	g->str[g->len] = 0;
}
static void g_string_append_len(GString *g, const char *s, size_t n)
{
	while (g->len + n + 1 > g->allocated_len) {
		g->allocated_len *= 2;
		g->str = realloc(g->str, g->allocated_len);
	}
	memcpy(g->str + g->len, s, n);
	g->len += n;
	g->str[g->len] = 0;
}
static void g_string_append(GString *g, const char *s)
{
	g_string_append_len(g, s, strlen(s));
}
#endif

enum {
	YISH_TABLE_ARRAYS = 1,	/* multi-col → array of arrays */
	YISH_KEEP_HASH    = 2,	/* keep "# " lines as $comment */
	YISH_FLAT_COL1    = 4,	/* if all rows 1 effective col after trim nums — still arrays if >1 token */
};

/* ---- json escape scalar ---- */
static void json_esc(GString *out, const char *s, size_t n)
{
	g_string_append_c(out, '"');
	for (size_t i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];
		switch (c) {
		case '"':  g_string_append(out, "\\\""); break;
		case '\\': g_string_append(out, "\\\\"); break;
		case '\n': g_string_append(out, "\\n"); break;
		case '\r': g_string_append(out, "\\r"); break;
		case '\t': g_string_append(out, "\\t"); break;
		default:
			if (c < 0x20) {
				char b[8];
				snprintf(b, sizeof b, "\\u%04x", c);
				g_string_append(out, b);
			} else
				g_string_append_c(out, (char)c);
		}
	}
	g_string_append_c(out, '"');
}

static const char *skip_ws(const char *s, const char *e)
{
	while (s < e && (*s == ' ' || *s == '\t'))
		s++;
	return s;
}

/* indent level: pairs of spaces at line start */
static int line_depth(const char *s, const char *e, const char **content)
{
	int d = 0;
	while (s + 1 < e && s[0] == ' ' && s[1] == ' ') {
		s += 2;
		d++;
	}
	*content = s;
	return d;
}

static int is_hash_comment(const char *s, const char *e)
{
	s = skip_ws(s, e);
	return (s + 1 < e && s[0] == '#' && s[1] == ' ');
}

/* split row by whitespace runs → tokens in place via pointers */
#define YISH_MAX_COLS 16
static int split_cols(const char *s, const char *e,
		      const char *o[YISH_MAX_COLS], size_t ol[YISH_MAX_COLS])
{
	int n = 0;
	while (s < e && n < YISH_MAX_COLS) {
		s = skip_ws(s, e);
		if (s >= e)
			break;
		const char *a = s;
		while (s < e && *s != ' ' && *s != '\t')
			s++;
		o[n] = a;
		ol[n] = (size_t)(s - a);
		n++;
	}
	return n;
}

/* detect table-ish: no trailing ':', not key: value */
static int looks_like_table_line(const char *s, const char *e)
{
	if (s >= e)
		return 0;
	if (is_hash_comment(s, e))
		return 0;
	/* key: */
	for (const char *p = s; p < e; p++) {
		if (*p == ':')
			return 0;
	}
	return 1;
}

/**
 * yaml_ish_to_json — MCP path
 * MVP: treat document as sequence of table rows → JSON array of arrays (or strings).
 * Non-table lines → {"$comment":"..."} unless "# " dropped.
 * Empty lines end a block (ignored as separators).
 */
int yaml_ish_to_json(GString *out, const char *src, size_t len, int flags)
{
	if (!out || !src)
		return -1;
	if (len == 0) {
		g_string_append(out, "[]");
		return 0;
	}

	const char *end = src + len;
	const char *p = src;
	int first = 1;
	int cols_mode = -1; /* -1 unknown, 1 single, 2 multi */

	g_string_append_c(out, '[');

	while (p < end) {
		const char *ls = p;
		while (p < end && *p != '\n')
			p++;
		const char *le = p;
		if (p < end && *p == '\n')
			p++;

		/* strip CR */
		if (le > ls && le[-1] == '\r')
			le--;

		if (ls == le)
			continue; /* empty line */

		const char *body;
		(void)line_depth(ls, le, &body);

		if (is_hash_comment(body, le)) {
			if (!(flags & YISH_KEEP_HASH))
				continue;
		}

		if (looks_like_table_line(body, le)) {
			const char *tok[YISH_MAX_COLS];
			size_t tl[YISH_MAX_COLS];
			int nc = split_cols(body, le, tok, tl);
			if (nc == 0)
				continue;
			if (cols_mode < 0)
				cols_mode = (nc == 1) ? 1 : 2;

			if (!first)
				g_string_append_c(out, ',');
			first = 0;

			if (cols_mode == 1 || nc == 1) {
				/* array of string: last token if multi-space size+name prefer all as multi */
				if (nc == 1) {
					json_esc(out, tok[0], tl[0]);
				} else if (flags & YISH_TABLE_ARRAYS) {
					g_string_append_c(out, '[');
					for (int i = 0; i < nc; i++) {
						if (i)
							g_string_append_c(out, ',');
						json_esc(out, tok[i], tl[i]);
					}
					g_string_append_c(out, ']');
				} else {
					/* default multi → array of arrays */
					g_string_append_c(out, '[');
					for (int i = 0; i < nc; i++) {
						if (i)
							g_string_append_c(out, ',');
						json_esc(out, tok[i], tl[i]);
					}
					g_string_append_c(out, ']');
				}
			} else {
				g_string_append_c(out, '[');
				for (int i = 0; i < nc; i++) {
					if (i)
						g_string_append_c(out, ',');
					json_esc(out, tok[i], tl[i]);
				}
				g_string_append_c(out, ']');
			}
			continue;
		}

		/* unparsed → $comment */
		if (!first)
			g_string_append_c(out, ',');
		first = 0;
		g_string_append(out, "{\"$comment\":");
		json_esc(out, body, (size_t)(le - body));
		g_string_append_c(out, '}');
	}

	g_string_append_c(out, ']');
	return 0;
}

/**
 * yaml_ish_highlight — CLI path (optional color)
 * MVP: pass through with optional green for tokens that look like keys (word:)
 */
int yaml_ish_highlight(GString *out, const char *src, size_t len, int color)
{
	if (!out || !src)
		return -1;
	const char *end = src + len;
	const char *p = src;
	while (p < end) {
		const char *ls = p;
		while (p < end && *p != '\n')
			p++;
		const char *le = p;
		size_t n = (size_t)(le - ls);
		if (color) {
			const char *body;
			line_depth(ls, le, &body);
			size_t klen = 0;
			while (body + klen < le && (isalnum((unsigned char)body[klen]) || body[klen] == '_'))
				klen++;
			if (klen && body + klen < le && body[klen] == ':') {
				g_string_append_len(out, ls, (size_t)(body - ls));
				g_string_append(out, "\033[32m");
				g_string_append_len(out, body, klen);
				g_string_append(out, "\033[0m");
				g_string_append_len(out, body + klen, (size_t)(le - body - klen));
			} else
				g_string_append_len(out, ls, n);
		} else
			g_string_append_len(out, ls, n);
		if (p < end && *p == '\n') {
			g_string_append_c(out, '\n');
			p++;
		}
	}
	return 0;
}

#ifdef TEST_YAML_ISH
int main(void)
{
	const char *sample =
		"     883 ANT_RESOLVER.md\n"
		"    3886 ANT_RESOLVER.ru.md\n"
		"# next_cursor=2 eof=0 count=99\n"
		"weird line without cols:\n";

	GString *j = g_string_sized_new(1024);
	yaml_ish_to_json(j, sample, strlen(sample), YISH_TABLE_ARRAYS);
	printf("JSON: %s\n", j->str);

	const char *one =
		"a.so\n"
		"b.so\n"
		"# next_cursor=-1 eof=1\n";
	GString *j2 = g_string_sized_new(256);
	yaml_ish_to_json(j2, one, strlen(one), 0);
	printf("JSON1: %s\n", j2->str);
	return 0;
}
#endif
