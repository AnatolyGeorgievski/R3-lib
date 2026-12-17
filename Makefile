# libr3 — встраиваемая библиотека.
# Карантин r3_stream.c и r3_core_strncpy.c живёт в godminer, сюда не копируется.
# elf.c живёт здесь. В LIB_SRC не входит: applet, сборка netd и e9pro пока берёт свою копию.
# r3_mcp.c в LIB_SRC не входит. Живой файл — R3-net/src/r3_mcp.c.
# kuzn входит в LIB_SRC на aarch64 и x86_64.
# lz4/lzjb2 остаются в godminer, пока нет прогона.
# Канон: docs/канон.md
# make -C /path/to/R3-lib
# make -C /path/to/R3-lib ARCH=x86_64
# В приложении: gcc -fPIC app.c -I/path/to/R3-lib/src -L/path/to/R3-lib/build/gnu-x86_64 -l:libr3.so

ARCH  ?= $(shell uname -m)
UNAME ?= $(shell uname -o)
OBJDIR ?= .obj
PREFIX ?= /usr
DESTDIR ?=
CROSS_COMPILE ?=

ifeq ($(ARCH),armv7)
  OPTIMIZATION = -march=armv7-a -mtune=cortex-a8 -mfpu=neon -mfloat-abi=hard
else ifeq ($(ARCH),armhf)
  OPTIMIZATION = -march=armv7-a -mtune=cortex-a8 -mfpu=neon -mfloat-abi=hard
else ifeq ($(ARCH),aarch64)
  OPTIMIZATION = -march=armv8-a+crypto
else ifeq ($(ARCH),x86_64)
  OPTIMIZATION = -march=native
endif
OPTIMIZATION += -ffast-math -ftree-vectorize

CC = $(CROSS_COMPILE)gcc $(OPTIMIZATION)
AR = $(CROSS_COMPILE)ar
RANLIB = $(CROSS_COMPILE)ranlib

CFLAGS  = -std=gnu11 -O3 -fPIC -I src
LDFLAGS = -s -pthread
vpath %.c src

ifeq ($(UNAME),GNU/Linux)
CFLAGS += -D_GNU_SOURCE -U_FORTIFY_SOURCE -fno-stack-protector
CFLAGS += -D_BITS_STDIO_H
endif

ifeq ($(ARCH),aarch64)
LIB_SRC += sha256_arm.c aes_arm.c kuzn_neon.c
else ifeq ($(ARCH),x86_64)
LIB_SRC += sha256_ni.c aes_ni.c ml_kem.c
# kuzn_clmul.c 
else
LIB_SRC += sha256.c
endif

LIB_SRC += \
	rsa.c der.c mpz.c hmac.c base64.c passwd.c crc32.c crc5.c uuid.c \
	gzip.c deflate.c huffman.c png.c topol.c chacha20.c poly1305.c sm3.c \
	siphash.c farmhash64.c shake256.c doc_id.c sdnv.c h128.c mwc64.c xxh64.c
LIB_SRC += \
	r3_core.c r3_runtime.c r3_dirent.c r3_sched.c r3_mutex.c r3_sem.c \
	r3_signal.c r3_stdio.c r3_stdlib.c r3_random.c r3_syslog.c r3_unistd.c \
	r3_mapped.c r3_eventfd.c r3_socket.c r3_select.c r3_getline.c
# r3_ldso.c r3_io_uring.c 
LIB_SRC += \
	r3_core_basename.c r3_core_ctype.c r3_core_locale.c \
	r3_core_strchr.c r3_core_strrchr.c r3_core_strstr.c r3_core_strspn.c r3_core_strcspn.c \
	r3_core_strncasecmp.c r3_core_strptime.c r3_core_perror.c \
	r3_core_strcpy.c r3_core_strcmp.c r3_core_strncmp.c r3_core_strlen.c \
	r3_core_memcpy.c r3_core_memset.c r3_core_memcmp.c r3_core_memmove.c \
	r3_core_memrchr.c r3_core_strnlen.c \
	r3_core_strftime.c r3_core_strtod.c r3_core_gmtime.c r3_core_time.c \
	r3_core_vsnprintf.c
LIB_SRC += \
	async_queue.c cbor.c json.c json_schema.c uri_query.c \
	r3_slice.c r3_malloc.c r3_slist.c r3_slist_insert.c r3_gnode.c r3_tree.c r3_string.c r3_quark.c \
	r3_error.c r3_thread_pool.c r3_args.c r3_log.c \
	r3_file.c r3_getopt.c r3_utf8.c r3_swar.c \
	yaml.c yaml_ish.c regex.c glob_match.c glob.c elf.c

# libc: gnu | musl. Каталог сборки не смешивает .o разных компиляторов.
LIBC  ?= gnu
BUILD := build/$(LIBC)-$(ARCH)
OBJ   := $(OBJDIR)/$(LIBC)-$(ARCH)
LIB_STATIC = $(BUILD)/libr3.a
LIB_SHARED = $(BUILD)/libr3.so
LIB_OBJECTS := $(addprefix $(OBJ)/,$(LIB_SRC:.c=.o))

.PHONY: all shared static clean
all: shared static

shared: $(LIB_SHARED)
static: $(LIB_STATIC)

$(LIB_STATIC): $(LIB_OBJECTS)
	@mkdir -p $(BUILD)
	$(AR) rcs $@ $^
	$(RANLIB) $@

$(LIB_SHARED): $(LIB_OBJECTS)
	@mkdir -p $(BUILD)
	$(CC) -shared -o $@ $^ $(LDFLAGS)

$(OBJ)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD) $(OBJ)
