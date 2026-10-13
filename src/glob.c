/* SPDX-License-Identifier: (GPL-2.0 OR MIT)
 * \file glob.c — POSIX glob(3) поверх dirent_page + glob_match (zero-copy page)
 *
 * Стиль R3: нет readdir/opendir; обход каталога = open + dirent_page (стек-буфер).
 * Совпадение имён — внутри dirent_page → glob_match (pattern).
 * gl_pathv: единственные heap-копии полных путей (контракт POSIX glob_t).
 * Без tilde / ** / GLOB_ALTDIRFUNC (как урезанный musl).
 */
#include "glob.h"
#include "r3_runtime.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#ifndef O_DIRECTORY
#define O_DIRECTORY 0
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

#define GLOB_PAGE 4096

static int has_meta(const char *p)
{
	for (; *p; p++) {
		if (*p == '\\' && p[1]) {
			p++;
			continue;
		}
		if (*p == '*' || *p == '?' || *p == '[' || *p == '{')
			return 1;
	}
	return 0;
}

static int append_path(glob_t *g, const char *path)
{
	size_t n = g->gl_pathc + g->gl_offs + 2;
	char **nv = (char **)realloc(g->gl_pathv, n * sizeof(char *));
	char *s;
	if (!nv)
		return -1;
	g->gl_pathv = nv;
	s = strdup(path);
	if (!s)
		return -1;
	g->gl_pathv[g->gl_offs + g->gl_pathc++] = s;
	g->gl_pathv[g->gl_offs + g->gl_pathc] = NULL;
	return 0;
}

typedef struct {
	glob_t *g;
	const char *dir;
	size_t dlen; /* 0 = cwd, имена без префикса */
	int flags;
	int err;
} glob_ctx_t;

static int glob_on_ent(const dirent_t *d, void *user_data)
{
	glob_ctx_t *cx = user_data;
	char path[512];
	size_t nlen;

	if (!d || !d->d_name[0])
		return 0;
	/* скрытые: только если pattern с '.' — фильтр в dirent_page по pattern;
	 * dirent_page уже отфильтровал glob_match и отбросил . / .. */

	nlen = strlen(d->d_name);
	if (cx->dlen) {
		if (cx->dlen + 1 + nlen + 2 >= sizeof(path))
			return 0;
		memcpy(path, cx->dir, cx->dlen);
		path[cx->dlen] = '/';
		memcpy(path + cx->dlen + 1, d->d_name, nlen + 1);
	} else {
		if (nlen + 2 >= sizeof(path))
			return 0;
		memcpy(path, d->d_name, nlen + 1);
	}
	if (cx->flags & GLOB_MARK) {
		struct stat st;
		if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
			size_t L = strlen(path);
			if (L + 2 < sizeof(path) && path[L - 1] != '/') {
				path[L] = '/';
				path[L + 1] = '\0';
			}
		}
	}
	if (append_path(cx->g, path) < 0) {
		cx->err = GLOB_NOSPACE;
		return 1; /* stop page */
	}
	return 0;
}

static int match_dir_page(const char *dir, const char *pat, int flags,
                          int (*errfunc)(const char *, int), glob_t *g)
{
	int fd;
	char page[GLOB_PAGE];
	int cursor = 0, next = 0;
	glob_ctx_t cx;
	const char *open_path = (dir && dir[0]) ? dir : ".";

	fd = open(open_path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd < 0) {
		if (errfunc && errfunc(open_path, errno))
			return GLOB_ABORTED;
		if (flags & GLOB_ERR)
			return GLOB_ABORTED;
		return 0;
	}

	cx.g = g;
	cx.flags = flags;
	cx.err = 0;
	if (dir && dir[0] && !(dir[0] == '.' && dir[1] == '\0')) {
		cx.dir = dir;
		cx.dlen = strlen(dir);
	} else {
		cx.dir = NULL;
		cx.dlen = 0;
	}

	do {
		int n = dirent_page(fd, page, sizeof(page),
		                    pat, pat ? strlen(pat) : 0,
		                    glob_on_ent, &cx, cursor, &next);
		if (n < 0) {
			close(fd);
			if (errfunc && errfunc(open_path, errno))
				return GLOB_ABORTED;
			return (flags & GLOB_ERR) ? GLOB_ABORTED : 0;
		}
		if (cx.err) {
			close(fd);
			return cx.err;
		}
		cursor = next;
	} while (next >= 0);

	close(fd);
	return 0;
}

int glob(const char *pattern, int flags,
         int (*errfunc)(const char *epath, int eerrno), glob_t *pglob)
{
	const char *slash, *base, *dir;
	char dirbuf[256];
	int r;

	if (!pattern || !pglob)
		return GLOB_NOSPACE;

	if (!(flags & GLOB_APPEND)) {
		pglob->gl_pathc = 0;
		pglob->gl_pathv = NULL;
		if (!(flags & GLOB_DOOFFS))
			pglob->gl_offs = 0;
		if (pglob->gl_offs) {
			pglob->gl_pathv =
			    (char **)calloc(pglob->gl_offs + 1, sizeof(char *));
			if (!pglob->gl_pathv)
				return GLOB_NOSPACE;
		}
	}
	pglob->gl_flags = flags;

	if ((flags & GLOB_NOMAGIC) || !has_meta(pattern)) {
		if (append_path(pglob, pattern) < 0)
			return GLOB_NOSPACE;
		return 0;
	}

	slash = strrchr(pattern, '/');
	if (slash) {
		size_t dl = (size_t)(slash - pattern);
		if (dl >= sizeof(dirbuf))
			return GLOB_NOSPACE;
		if (dl == 0) {
			dirbuf[0] = '/';
			dirbuf[1] = '\0';
		} else {
			memcpy(dirbuf, pattern, dl);
			dirbuf[dl] = '\0';
		}
		dir = dirbuf;
		base = slash + 1;
	} else {
		dir = ".";
		base = pattern;
	}
	if (!base[0])
		base = "*";

	r = match_dir_page(dir, base, flags, errfunc, pglob);
	if (r != 0)
		return r;

	if (pglob->gl_pathc == 0) {
		if (flags & GLOB_NOCHECK) {
			if (append_path(pglob, pattern) < 0)
				return GLOB_NOSPACE;
			return 0;
		}
		return GLOB_NOMATCH;
	}
	return 0;
}

void globfree(glob_t *pglob)
{
	size_t i;
	if (!pglob || !pglob->gl_pathv)
		return;
	for (i = 0; i < pglob->gl_offs + pglob->gl_pathc; i++)
		free(pglob->gl_pathv[i]);
	free(pglob->gl_pathv);
	pglob->gl_pathv = NULL;
	pglob->gl_pathc = 0;
}
