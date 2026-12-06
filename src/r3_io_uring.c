#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/socket.h>
#include <linux/io_uring.h>
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>
#include "r3_syscall.h"
#include "r3_runtime.h"

#if defined(__x86_64__) || defined(__aarch64__) || defined(__riscv) && (__riscv_xlen == 64)
	// #ifndef SYS_io_uring_enter
	// 	#define SYS_io_uring_enter 426
	// #endif
	#define R3_PAGE_SIZE       4096
	#define R3_PAYLOAD_PAGES   2
	#define R3_BLOCK_SIZE      (R3_PAYLOAD_PAGES * R3_PAGE_SIZE)
	#define R3_SIGSET_SIZE     8

#elif defined(__arm__) || defined(__thumb__)
	// #ifndef SYS_io_uring_enter
	// 	#define SYS_io_uring_enter 426
	// #endif
	#define R3_PAGE_SIZE       4096
	#define R3_PAYLOAD_PAGES   1
	#define R3_BLOCK_SIZE      (R3_PAYLOAD_PAGES * R3_PAGE_SIZE)
	#define R3_BLOCK_SIZE_X86  8192
	#define R3_SIGSET_SIZE     4

#else
	#error "Unsupported architecture"
#endif

struct r3_io_uring_sq {
	unsigned *head;
	unsigned *tail;
	unsigned *ring_mask;
	unsigned *array;
	struct io_uring_sqe *sqes;
};

struct r3_io_uring {
	int ring_fd;
	struct r3_io_uring_sq sq;
};

static inline struct io_uring_sqe *r3_get_sqe(struct r3_io_uring *ring) {
	struct r3_io_uring_sq *sq = &ring->sq;
	unsigned next = *sq->tail + 1;
	unsigned mask = *sq->ring_mask;
	
	if (next - *sq->head > mask + 1) {
		return NULL;
	}
	
	struct io_uring_sqe *sqe = &sq->sqes[*sq->tail & mask];
	*sq->tail = next;
	return sqe;
}

int r3_zerocopy_send_raw(struct r3_io_uring *ring, int socket_fd, const void *hdr_buf, size_t hdr_len, const void *page_buffer) {
	struct io_uring_sqe *sqe = r3_get_sqe(ring);
	if (!sqe) {
		return -1;
	}

	struct iovec iov[2];
	iov[0].iov_base = (void *)hdr_buf;
	iov[0].iov_len  = hdr_len;
	iov[1].iov_base = (void *)page_buffer;
	iov[1].iov_len  = R3_BLOCK_SIZE;

	struct msghdr msg = {
		.msg_iov    = iov,
		.msg_iovlen = 2
	};

	__builtin_bzero(sqe, sizeof(struct io_uring_sqe));
	sqe->opcode    = IORING_OP_SENDMSG;
	sqe->fd        = socket_fd;
	sqe->addr      = (uintptr_t)&msg;
	sqe->msg_flags = MSG_ZEROCOPY;

	long submitted = _syscall(SYS_io_uring_enter, 
							(long)ring->ring_fd, 
							(long)1, 
							(long)1, 
							(long)IORING_ENTER_GETEVENTS, 
							(uintptr_t)NULL, 
							(long)R3_SIGSET_SIZE);
	                                   
	return (submitted >= 0) ? 0 : -2;
}
int r3_zerocopy_recv_raw(struct r3_io_uring *ring, int socket_fd, void *hdr_buf, size_t hdr_max_len, void *page_buffer) {
	struct io_uring_sqe *sqe = r3_get_sqe(ring);
	if (!sqe) {
		return -1;
	}

	struct iovec iov[2];
	iov[0].iov_base = hdr_buf;
	iov[0].iov_len  = hdr_max_len;
	iov[1].iov_base = page_buffer;
	iov[1].iov_len  = R3_BLOCK_SIZE;

	struct msghdr msg = {
		.msg_iov    = iov,
		.msg_iovlen = 2
	};

	__builtin_bzero(sqe, sizeof(struct io_uring_sqe));
	sqe->opcode = IORING_OP_RECVMSG;
	sqe->fd     = socket_fd;
	sqe->addr   = (uintptr_t)&msg;
	sqe->flags  = 0;

	long submitted = _syscall(SYS_io_uring_enter, 
							(long)ring->ring_fd, 
							1, 
							1, 
							IORING_ENTER_GETEVENTS, 
							(uintptr_t)NULL, 
							(long)R3_SIGSET_SIZE);
	                                   
	return (submitted >= 0) ? 0 : -2;
}
