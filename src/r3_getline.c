/* SPDX-License-Identifier: (GPL-2.0 OR MIT)
 * r3_getline.c — fgets / getline / getdelim (fileno+read).
 * 🦋 *lineptr — mmap, не malloc: free(line) после getline нельзя (см. mcp_stdio_loop).
 *    Освобождение неоднозначно. Так до полного вытеснения malloc/free.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>

#ifndef R3_IO_BUF_SIZE
#define R3_IO_BUF_SIZE 4096
#endif

#undef fgets
#undef getline
#undef getdelim
#undef __getdelim

char *fgets(char *restrict s, int n, FILE *restrict stream)
{
	if (!s || n <= 1 || !stream)
		return NULL;
	int fd = fileno(stream);
	if (fd < 0)
		return NULL;
	int i = 0;
	while (i < n - 1) {
		unsigned char c;
		ssize_t r = read(fd, &c, 1);
		if (r < 0)
			return NULL;
		if (r == 0)
			break;
		s[i++] = (char)c;
		if (c == '\n')
			break;
	}
	s[i] = '\0';
	return i == 0 ? NULL : s;
}

ssize_t getdelim(char **restrict lineptr, size_t *restrict n, int delim,
		 FILE *restrict stream)
{
	if (!lineptr || !n || !stream) {
		errno = EINVAL;
		return -1;
	}
	int fd = fileno(stream);
	if (fd < 0)
		return -1;
	if (*lineptr == NULL || *n == 0) {
		*n = R3_IO_BUF_SIZE;
		void *map = mmap(NULL, *n, PROT_READ | PROT_WRITE,
				 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (map == MAP_FAILED)
			return -1;
		*lineptr = (char *)map;
	}
	size_t len = 0;
	for (;;) {
		if (len + 1 >= *n) {
			size_t nn = *n * 2;
			void *p = mremap(*lineptr, *n, nn, MREMAP_MAYMOVE);
			if (p == MAP_FAILED)
				return -1;
			*lineptr = (char *)p;
			*n = nn;
		}
		unsigned char c;
		ssize_t r = read(fd, &c, 1);
		if (r < 0)
			return -1;
		if (r == 0)
			break;
		(*lineptr)[len++] = (char)c;
		if ((int)c == delim)
			break;
	}
	(*lineptr)[len] = '\0';
	return len == 0 ? -1 : (ssize_t)len;
}

ssize_t getline(char **restrict lineptr, size_t *restrict n, FILE *restrict stream)
{
	return getdelim(lineptr, n, '\n', stream);
}
