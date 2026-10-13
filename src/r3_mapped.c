/*! \file r3_mapped.c — GMappedFile on mmap (R3 freestanding)
 *
 *  Rules:
 *    - Regular files only.
 *    - Empty file → length 0, contents NULL (no mmap of size 0).
 *    - MAP_PRIVATE always: safe for temporary in-place writes (json_tag NUL)
 *      and never dirties the backing store.
 *    - PROT_WRITE only if writable=true (still PRIVATE copy-on-write).
 *    - Large BMU (~20 MiB): map whole file once; prefer over fread loops.
 *
 *  Grow path (decompress / MCP output): g_mapped_anon_* + mremap page-aligned.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <string.h>

#include "glib.h"

#ifndef PAGE_SIZE
#define PAGE_SIZE 0x1000
#endif

struct _GMappedFile {
	void  *contents;
	size_t length;
	size_t map_size;	/* allocated map (≥ length); for mremap growth */
	int    ref_count;
	int    anon;		/* 1 = MAP_ANONYMOUS (no file) */
};

static size_t page_up(size_t n)
{
	return (n + (PAGE_SIZE - 1)) & ~(size_t)(PAGE_SIZE - 1);
}

GMappedFile *g_mapped_file_new_from_fd(int fd, bool writable, GError **error)
{
	(void)error;
	struct stat st;
	if (fstat(fd, &st) < 0)
		return NULL;
	if (!S_ISREG(st.st_mode))
		return NULL;

	/* empty: valid object, no mapping */
	if (st.st_size == 0) {
		GMappedFile *file = g_slice_alloc0(sizeof(GMappedFile));
		if (!file)
			return NULL;
		file->ref_count = 1;
		return file;
	}

	size_t len = (size_t)st.st_size;
	int prot = PROT_READ | (writable ? PROT_WRITE : 0);
	/* PRIVATE: COW if writable; RO SHARED was fine but PRIVATE is uniform
	 * and matches MCP/json temporary writes without polluting the file. */
	int flags = MAP_PRIVATE;
	void *map = mmap(NULL, len, prot, flags, fd, 0);
	if (map == MAP_FAILED)
		return NULL;

	GMappedFile *file = g_slice_alloc(sizeof(GMappedFile));
	if (!file) {
		munmap(map, len);
		return NULL;
	}
	file->contents  = map;
	file->length    = len;
	file->map_size  = len;
	file->ref_count = 1;
	file->anon      = 0;
	return file;
}

GMappedFile *g_mapped_file_new(const char *filename, bool writable, GError **error)
{
	int flags = writable ? O_RDWR : O_RDONLY;
#if defined(O_BINARY)
	flags |= O_BINARY;
#endif
	int fd = open(filename, flags);
	if (fd < 0)
		return NULL;
	GMappedFile *file = g_mapped_file_new_from_fd(fd, writable, error);
	close(fd);
	return file;
}

/** Anonymous growable buffer (gunzip / MCP pdu). Initial size page-rounded. */
GMappedFile *g_mapped_anon_new(size_t hint, GError **error)
{
	(void)error;
	size_t map_size = page_up(hint ? hint : PAGE_SIZE);
	void *map = mmap(NULL, map_size, PROT_READ | PROT_WRITE,
			 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (map == MAP_FAILED)
		return NULL;
	GMappedFile *file = g_slice_alloc(sizeof(GMappedFile));
	if (!file) {
		munmap(map, map_size);
		return NULL;
	}
	file->contents  = map;
	file->length    = 0;
	file->map_size  = map_size;
	file->ref_count = 1;
	file->anon      = 1;
	return file;
}

/** Grow mapping to at least need bytes of capacity; length unchanged. */
int g_mapped_file_ensure(GMappedFile *file, size_t need)
{
	if (!file)
		return -1;
	if (need <= file->map_size)
		return 0;
	size_t nsz = page_up(need);
#ifdef MREMAP_MAYMOVE
	void *p = mremap(file->contents, file->map_size, nsz, MREMAP_MAYMOVE);
	if (p == MAP_FAILED)
		return -1;
	file->contents = p;
	file->map_size = nsz;
	return 0;
#else
	(void)nsz;
	return -1;
#endif
}

/** Set logical length (must be ≤ map_size). */
void g_mapped_file_set_length(GMappedFile *file, size_t len)
{
	if (file && len <= file->map_size)
		file->length = len;
}

GMappedFile *g_mapped_file_ref(GMappedFile *file)
{
	if (file)
		file->ref_count++;
	return file;
}

void g_mapped_file_unref(GMappedFile *file)
{
	if (!file)
		return;
	if (--file->ref_count == 0) {
		if (file->contents && file->map_size)
			munmap(file->contents, file->map_size);
		g_slice_free(GMappedFile, file);
	}
}


/**
 * Ensure buffer is a C-string: map must be PRIVATE|WRITE capable.
 * Extends mapping by ≥1 byte via mremap and writes trailing NUL.
 * Required for json_value()/strlen-based parsers (mcp_server_init).
 * @return 0 ok, -1 fail (leave file unchanged on ensure fail)
 */
int g_mapped_file_make_cstring(GMappedFile *file)
{
	if (!file)
		return -1;
	if (file->length == 0) {
		/* empty object: allocate one page anon-like via ensure after fake map */
		if (!file->contents) {
			void *map = mmap(NULL, PAGE_SIZE, PROT_READ | PROT_WRITE,
					 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
			if (map == MAP_FAILED)
				return -1;
			file->contents = map;
			file->map_size = PAGE_SIZE;
			file->anon = 1;
		}
		((char *)file->contents)[0] = '\0';
		file->length = 0;
		return 0;
	}
	char *p = (char *)file->contents;
	/* already terminated inside mapped range */
	if (p[file->length - 1] == '\0')
		return 0;
	if (g_mapped_file_ensure(file, file->length + 1) != 0)
		return -1;
	p = (char *)file->contents;
	p[file->length] = '\0';
	/* length stays logical file size; NUL sits at [length] within map_size */
	return 0;
}

char *g_mapped_file_get_contents(GMappedFile *file)
{
	return file ? (char *)file->contents : NULL;
}

size_t g_mapped_file_get_length(GMappedFile *file)
{
	return file ? file->length : 0;
}

size_t g_mapped_file_get_map_size(GMappedFile *file)
{
	return file ? file->map_size : 0;
}
