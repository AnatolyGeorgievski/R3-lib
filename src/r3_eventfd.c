/* SPDX-License-Identifier: (GPL-2.0 OR MIT) */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include "r3_syscall.h"
#include "r3_runtime.h"
#include "r3_eventfd.h"

int r3_eventfd_create(unsigned int initval, int flags)
{
	long res = _syscall(SYS_eventfd2, (long)initval, (long)flags, 0, 0, 0, 0);
	return _posix_return(res);
}

ssize_t r3_eventfd_write(int fd, uint64_t value)
{
	long res = _syscall(SYS_write, (long)fd, (uintptr_t)&value, 8, 0, 0, 0);
	return _posix_return_ssize(res);
}

ssize_t r3_eventfd_read(int fd, uint64_t *value)
{
	if (!value) {
		_tls_errno = EINVAL;
		return -1;
	}
	long res = _syscall(SYS_read, (long)fd, (uintptr_t)value, 8, 0, 0, 0);
	return _posix_return_ssize(res);
}
