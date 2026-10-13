// SPDX-License-Identifier: (GPL-2.0 OR MIT)
/*! \file glob_match.c — Linux lib/glob.c core + thin shell extensions
 *
 *  Core: * ? [class] \     (Linux kernel)
 *  Layer: negative classes [^…] via GLOB_CLASS_NEG, 
 *         brace {a,b,c} expansion
 */
#include <stddef.h>
#include <stdbool.h>
#include "r3_runtime.h"

/* Complement lead-in for [class]: kernel uses '!', regex-style '^' optional */
#ifndef GLOB_CLASS_NEG
#define GLOB_CLASS_NEG '!'
#endif
/* Second accepted lead-in (0 = disabled). Default: also accept '^' */
#ifndef GLOB_CLASS_NEG2
#define GLOB_CLASS_NEG2 '^'
#endif
#ifndef GLOB_ALLOW_CARET_NEG
#define GLOB_ALLOW_CARET_NEG 1
#endif

/* ---- kernel core (lib/glob.c), unchanged logic -------------------------- */
// bool __pure glob_match_core(char const *pat, char const *str) {
// 	return glob_match_str(pat, str, NULL);
// }

bool glob_match_core(char const *pat, char const *str, char const *str_end)
{
	char const *back_pat = NULL, *back_str = NULL;

	for (;;) {
		unsigned char c = (str_end && str >= str_end) ? '\0' : (unsigned char)*str;
		unsigned char d = (unsigned char)*pat++;

		str++;

		switch (d) {
		case '?':
			if (c == '\0')
				return false;
			break;
		case '*':
			if (*pat == '\0')
				return true;
			back_pat = pat;
			back_str = --str;
			break;
		case '[': {
			if (c == '\0')
				return false;
			bool inverted = (*pat == (char)GLOB_CLASS_NEG);
#if GLOB_ALLOW_CARET_NEG
			if (!inverted && *pat == (char)GLOB_CLASS_NEG2)
				inverted = true;
#endif

			bool match = false;
			char const *class = inverted ? pat + 1 : pat;
			unsigned char a = (unsigned char)*class++;

			do {
				unsigned char b = a;

				if (a == '\0')
					goto literal;

				if (class[0] == '-' && class[1] != ']') {
					b = (unsigned char)class[1];
					if (b == '\0')
						goto literal;
					class += 2;
				}
				if (a <= c && c <= b)
					match = true;
			} while ((a = (unsigned char)*class++) != ']');

			if (match == inverted)
				goto backtrack;
			pat = class;
			}
			break;
		case '\\':
			d = (unsigned char)*pat++;
			/* fallthrough */
		default:
literal:
			if (c == d) {
				if (d == '\0')
					return true;
				break;
			}
backtrack:
			if (c == '\0' || !back_pat)
				return false;
			pat = back_pat;
			str = ++back_str;
			break;
		}
	}
}

/* ---- BEGIN brace layer {a,b,c} — shell-style, on top of kernel core ---- */
#if 1
/*
 * Expand first unescaped {...} alternative list into sequential patterns,
 * OR-match via glob_match_core. Nested braces not supported (thin layer).
 * No '{': falls through to core unchanged.
 */
static bool brace_match(char const *pat, char const *str)
{
	const char *p = pat;
	const char *open = NULL, *close = NULL;

	/* find first unescaped '{' … '}' */
	for (; *p; p++) {
		if (*p == '\\' && p[1]) {
			p++;
			continue;
		}
		if (*p == '{' && !open)
			open = p;
		else if (*p == '}' && open) {
			close = p;
			break;
		}
	}
	if (!open || !close)
		return glob_match_core(pat, str, NULL);

	/* prefix | { alt, alt, … } | suffix */
	size_t pre_len = (size_t)(open - pat);
	const char *suf = close + 1;
	char buf[256];
	size_t max = sizeof buf - 1;

	const char *alt = open + 1;
	while (alt <= close) {
		const char *comma = alt;
		while (comma < close && *comma != ',')
			comma++;

		size_t alt_len = (size_t)(comma - alt);
		size_t suf_len = 0;
		while (suf[suf_len])
			suf_len++;

		if (pre_len + alt_len + suf_len >= max)
			return false; /* pattern too long for stack buf */

		__builtin_memcpy(buf, pat, pre_len);
		__builtin_memcpy(buf + pre_len, alt, alt_len);
		__builtin_memcpy(buf + pre_len + alt_len, suf, suf_len);
		buf[pre_len + alt_len + suf_len] = '\0';

		if (glob_match_core(buf, str, NULL))
			return true;

		if (comma >= close)
			break;
		alt = comma + 1;
	}
	return false;
}
#endif

bool __pure glob_match(char const *pat, char const *str)
{
	if (!pat || !str)
		return false;
	/* brace only if pattern contains '{'; else pure kernel path */
	for (const char *p = pat; *p; p++) {
		if (*p == '\\' && p[1]) {
			p++;
			continue;
		}
		if (*p == '{')
			return brace_match(pat, str);
	}
	return glob_match_core(pat, str, NULL);
}
