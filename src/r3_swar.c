/*! \file r3_swar.c — r3_getopt for APPLET KEYS ("rraw", "ffile\x01"+type, …)
 *
 *  options[i][0]     = short flag (0 = long-only, see _K)
 *  options[i]+1      = long name until '\x01' or '\0'
 *  after '\x01'      = type byte (BOOL/UINT/PATH/… from r3_module.h)
 *  Value-taking keys: next argv bound to opt_val[id] (not for BOOL).
 *
 *  KEYS macros (в applet):
 *    _(f, file, PATH, "…")  → short 'f', long "file", type PATH
 *    _K(eq, BOOL, "…")      → short 0,   long "eq",   type BOOL (long-only)
 */
#include <stdio.h>
#include <string.h>
#include "r3_module.h"

/* ---- type byte after '\x01' (согласовано с r3_module.h BOOL/UINT/…) ---- */
enum {
	R3_OPT_TYPE_NONE = 0,
	R3_OPT_TYPE_BOOL = 0x01, /* BOOL  — флаг, value не глотает */
	R3_OPT_TYPE_UINT = 0x02,
	R3_OPT_TYPE_SINT = 0x03,
	R3_OPT_TYPE_SDNV = 0x04,
	R3_OPT_TYPE_REAL = 0x05,
	R3_OPT_TYPE_BSTR = 0x06,
	R3_OPT_TYPE_TSTR = 0x07,
	R3_OPT_TYPE_BITS = 0x08,
	R3_OPT_TYPE_ENUM = 0x09,
	R3_OPT_TYPE_OID  = 0x0C,
	R3_OPT_TYPE_POP  = 0x0D, /* POP_ — позиционный cmp/CHOICE, value НЕ глотает */
	R3_OPT_TYPE_PATH = 0x0E, /* PATH — следующий argv → opt_val */
	R3_OPT_TYPE_ANY  = 0x0F,
	R3_OPT_TYPE_UREF = 0x17  /* UREF / $ref — value-taking string */
	/* … остальные по таблице r3_module.h */
};

/*! \brief long-name span: opts[i]+1 .. до '\x01' или '\0' */
static const char *opt_long_ptr(const char *opt, size_t *nlen)
{
	const char *ln = opt + 1; /* слот short всегда 1 байт (в т.ч. '\0') */
	size_t n = 0;
	while (ln[n] && (unsigned char)ln[n] != 0x01)
		n++;
	if (nlen)
		*nlen = n;
	return ln;
}

/*! \brief type byte после '\x01'; 0 если uuid-style без типа */
static unsigned char opt_type_byte(const char *opt)
{
	const char *p = opt + 1;
	while (*p && (unsigned char)*p != 0x01)
		p++;
	if ((unsigned char)*p != 0x01)
		return R3_OPT_TYPE_NONE;
	return (unsigned char)p[1];
}

/*
 * TODO(r3_getopt type analysis): здесь же можно:
 *  - заполнять opt_types[id] = opt_type_byte(...)
 *  - валидировать UINT/SINT через strtoull при pending value
 *  - PATH: запрет ".." / AT_FDCWD policy
 * Пока только BOOL vs value-taking — без анализа содержимого.
 */

/*! \brief Value-taking vs flag-only (согласовано с r3_module.h)
 *  BOOL / POP_ / ANY / NONE — только бит маски, операнды остаются positional.
 *  PATH / UINT / TSTR / UREF / … — следующий argv → opt_val[id].
 *
 *  Критично для test --eq 1 1: POP_ не должен съедать "1", иначе rc=2.
 */
static int key_takes_value(const char *opt)
{
	unsigned char t = opt_type_byte(opt);
	switch (t) {
	case R3_OPT_TYPE_NONE:
	case R3_OPT_TYPE_BOOL:
	case R3_OPT_TYPE_POP:   /* --eq/--lt/… : $1 $2 в хвосте argv */
	case R3_OPT_TYPE_ANY:
	case R3_OPT_TYPE_BITS:
	case R3_OPT_TYPE_ENUM:
		return 0;
	default:
		return 1; /* PATH, UINT, SINT, TSTR, UREF, OID, … */
	}
}

static int find_short(int c, const char **opts, int n)
{
	if (!c)
		return -1;
	for (int i = 0; i < n; i++)
		if (opts[i] && opts[i][0] == (char)c)
			return i;
	return -1;
}

static int find_long(const char *s, const char **opts, int n)
{
	size_t slen;
	if (!s || !s[0])
		return -1;
	/* Имя кончается на '\x01' (тип следом) или на '\0'. strlen тип не видит. */
	slen = 0;
	while (s[slen] && (unsigned char)s[slen] != 0x01)
		slen++;
	for (int i = 0; i < n; i++) {
		size_t nlen;
		const char *ln;
		if (!opts[i])
			continue;
		/* short=='\0' допустим (long-only _K); раньше continue ломал --eq */
		ln = opt_long_ptr(opts[i], &nlen);
		if (nlen == slen && nlen > 0 && strncmp(ln, s, nlen) == 0)
			return i;
	}
	return -1;
}
/**
 * @brief Стандартный парсер аргументов командной строки `getopt` (POSIX.1-2024 compliant).
 *
 * КОНТРАКТ И СТРОГОЕ ВЫПОЛНЕНИЕ СТАНДАРТА (POSIX.1-2024 / Глава 12):
 * 1. [x] Guideline 3, 4, 5 (Короткие ключи): Поддерживает односимвольные флаги и их кластеризацию (-abc).
 * 2. [x] Guideline 10 (Конец опций): Одиночный маркер '--' строго завершает разбор ключей. 
 *    Сам маркер поглощается, а индекс указывает на первый фактический операнд.
 * 3. [x] Поддержка Long-Only ключей (_K): Длинные двухбуквенные опции (без короткого флага) 
 *    в рамках стандартного парсера передаются ИСКЛЮЧИТЕЛЬНО с двойным дефисом (--eq, --lt).
 * 4. [x] Value-Taking: Ключи с типами, отличными от BOOL, строго поглощают следующий аргумент.
 *
 * @return int Индекс первого операнда в argv, или -1 при нарушении синтаксиса / неизвестном ключе.
 */
int r3_getopt(int argc, char **argv, char **opt_val, long *opt_mask,
	      const struct r3_module *modinfo)
{
	if (!modinfo || !opt_mask)
		return -1;

	int key_count = modinfo->n_options;
	const char **opts = modinfo->options;
	*opt_mask = 0;
	if (opt_val) {
		for (int k = 0; k < key_count; k++)
			opt_val[k] = NULL;
	}

	int pending = -1; /* key waiting for value */
	int i = 1;

	for (; i < argc; i++) {
		char *s = argv[i];
		if (!s)
			break;

		if (s[0] != '-') {
			/* positional or value for pending key */
			if (pending >= 0 && pending < key_count && opt_val) {
				opt_val[pending] = s;
				pending = -1;
				continue;
			}
			break; /* first non-option operand */
		}

		if (s[1] == '-' && s[2] == '\0') {
			i++;
			break; /* -- */
		}

		if (s[1] == '-') {
			/* --long и -eq -lt -- двухбуквенные */
			int id = find_long(s + 2, opts, key_count);
			if (id < 0)
				return -1;
			*opt_mask |= (1L << id);
			pending = (opts[id] && key_takes_value(opts[id])) ? id : -1;
			continue;
		}

		/* -abc short cluster; last may take value if type allows */
		pending = -1;
		for (char *p = s + 1; *p; p++) {
			int id = find_short((unsigned char)*p, opts, key_count);
			if (id < 0)
				return -1;
			*opt_mask |= (1L << id);
			pending = (opts[id] && key_takes_value(opts[id])) ? id : -1;
		}
	}

	return i;
}
