/* SPDX-License-Identifier: (GPL-2.0 OR MIT)
 * r3_eventfd.h — thin eventfd2 wrapper (r3_eventfd.c)
 */
#ifndef R3_EVENTFD_H
#define R3_EVENTFD_H

#include <stdint.h>
#include <sys/types.h>

/* Linux eventfd2 flags (octal, match <sys/eventfd.h>) */
#ifndef R3_EFD_SEMAPHORE
#define R3_EFD_SEMAPHORE 000000001
#endif
#ifndef R3_EFD_CLOEXEC
#define R3_EFD_CLOEXEC   02000000
#endif
#ifndef R3_EFD_NONBLOCK
#define R3_EFD_NONBLOCK  00004000
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** eventfd2(initval, flags) → fd or -1 */
int r3_eventfd_create(unsigned int initval, int flags);

/** write 8-byte counter increment */
ssize_t r3_eventfd_write(int fd, uint64_t value);

/** read 8-byte counter (clears unless SEMAPHORE) */
ssize_t r3_eventfd_read(int fd, uint64_t *value);

#ifdef __cplusplus
}
#endif

#endif /* R3_EVENTFD_H */
