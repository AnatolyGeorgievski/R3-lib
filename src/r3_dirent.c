#define __USE_LARGEFILE64
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <stddef.h>
#include "r3_runtime.h"

#ifndef O_DIRECTORY
  #define O_DIRECTORY 0
#endif
#ifndef O_CLOEXEC
  #define O_CLOEXEC 0
#endif
/*
 * Внутренний лейаут структуры DIR для R3 Core.
 * Замещает непрозрачный тип из системного dirent.h.
 * Размер буфера 512 байт оптимален для стека/слайса и вмещает пачку linux_dirent64 пакетов.
 */
struct _DIR {
    int fd;                             // Системный дескриптор каталога из ядра Linux
    uint16_t buf_pos;                        // Текущая позиция каретки чтения внутри буфера dbuf
    uint16_t buf_end;
    // off_t tell;
    char buf[0];                     // Плоский буфер для сырых структур ядра linux_dirent64
};
#define ALLOC_SIZE    0x1000 /* 4096 байт — ровно одна страница ядра */

struct dirent *readdir(DIR *dirp)
{
    static struct dirent de;
    struct _DIR *dir = (struct _DIR *)dirp;
    if (!dir) return NULL;
	
    if (dir->buf_pos >= dir->buf_end) {
        size_t max_buf_len = ALLOC_SIZE - offsetof(struct _DIR, buf);
        
        ssize_t len = getdents64(dir->fd, dir->buf, max_buf_len);
        if (len <= 0) {
            return NULL; // Конец каталога или ошибка ядра
        }
        dir->buf_end = (uint16_t)len;
        dir->buf_pos = 0;
    }

    struct _r3_dirent *d = (struct _r3_dirent *)(dir->buf + dir->buf_pos);
    
    de.d_ino = d->d_ino;
    de.d_type = d->d_type;
    de.d_reclen = d->d_reclen;

    // Высокоскоростное freestanding-копирование
    size_t len = __builtin_strlen(d->d_name);
    __builtin_memcpy(de.d_name, d->d_name, len);
    de.d_name[len] = '\0';

    dir->buf_pos += d->d_reclen;
    return &de;
}
int closedir(DIR *dirp) {
    if (dirp != NULL) {
        struct _DIR *dir = (struct _DIR *)dirp;
        close(dir->fd);
        g_slice_free1(ALLOC_SIZE, dir);
    }
    return 0;
}
DIR *opendir(const char *name)
{
    if (!name) return NULL;
    int fd;
    struct _DIR *dir;

    // Прямой системный вызов открытия каталога с защитой от обычных файлов
    if ((fd = open(name, O_RDONLY | O_DIRECTORY | O_CLOEXEC)) < 0) {
        return NULL;
    }

    if (!(dir = (struct _DIR *)g_slice_alloc(ALLOC_SIZE))) {
		close(fd);
        return NULL;
    }

    dir->fd = fd;
    dir->buf_pos = 0;
    dir->buf_end = 0;

    return (DIR *)dir;
}

int dirfd(DIR *d) {
    if (!d) return -1;
    return ((struct _DIR *)d)->fd;
}

/* ---- dirent_page: getdents64 page + optional glob, callback, no GSList ---- */
extern int glob_match(char const *pat, char const *str); /* weak ok if no glob */

/**
 * Read one getdents64 page into caller buf, invoke fn for each matching entry.
 * No heap. Filtering via glob_match when pattern != NULL.
 * cursor/next_cursor: simple page index (0..); next_cursor=-1 at EOF.
 */
int dirent_page(int fd, void *buf, size_t buf_size,
                const char *pattern, size_t pat_len,
                dirent_fn fn, void *user_data,
                int cursor, int *next_cursor)
{
	(void)pat_len;
	(void)cursor;
	if (!buf || buf_size < 64 || !fn || !next_cursor)
		return -1;

	ssize_t res = getdents64(fd, buf, buf_size);
	if (res < 0)
		return -1;
	if (res == 0) {
		*next_cursor = -1;
		return 0;
	}

	int n = 0;
	size_t bpos = 0;
	while (bpos < (size_t)res) {
		dirent_t *d = (dirent_t *)((uint8_t *)buf + bpos);
		if (d->d_reclen == 0)
			break;
		bpos += d->d_reclen;
		/* skip . and .. always for stable ls/MCP tables */
		if (d->d_name[0] == '.' &&
		    (d->d_name[1] == '\0' ||
		     (d->d_name[1] == '.' && d->d_name[2] == '\0')))
			continue;
		if (pattern && pattern[0] && !glob_match(pattern, d->d_name))
			continue;
		if (fn(d, user_data) != 0)
			break;
		n++;
	}
	*next_cursor = cursor + 1;
	return n;
}
