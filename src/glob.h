/* SPDX-License-Identifier: (GPL-2.0 OR MIT)
 * \file glob.h — компактный POSIX glob поверх glob_match (R3)
 * Сверка с musl: те же флаги/коды; без GLOB_ALTDIRFUNC / tilde / **.
 */
#ifndef R3_GLOB_H
#define R3_GLOB_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	size_t gl_pathc;   /* число путей в gl_pathv */
	char **gl_pathv;   /* NULL-terminated; сначала gl_offs слотов могут быть NULL */
	size_t gl_offs;    /* резерв под GLOB_DOOFFS */
	int    gl_flags;   /* сохранённые flags */
} glob_t;

/* flags — подмножество POSIX / musl */
#define GLOB_ERR      0x0001
#define GLOB_MARK     0x0002  /* каталог → trailing '/' (опц.) */
#define GLOB_NOSORT   0x0004  /* не сортировать (по умолчанию у нас так) */
#define GLOB_DOOFFS   0x0008
#define GLOB_NOCHECK  0x0010  /* нет совпадений → вернуть сам pattern */
#define GLOB_APPEND   0x0020
#define GLOB_NOMAGIC  0x0040  /* нет meta → как литерал */

/* return */
#define GLOB_NOSPACE  1
#define GLOB_ABORTED  2
#define GLOB_NOMATCH  3

/**
 * \param pattern  шаблон (*,?,[] ; brace — если glob_match поддерживает)
 * \param flags    GLOB_NOSORT | GLOB_NOCHECK | …
 * \param errfunc  может быть NULL; ненулевой return → GLOB_ABORTED
 * \param pglob    результат; при APPEND дополняет существующий
 */
int glob(const char *pattern, int flags,
         int (*errfunc)(const char *epath, int eerrno),
         glob_t *pglob);
void globfree(glob_t *pglob);

#ifdef __cplusplus
}
#endif
#endif
