# libr3 — встраиваемая библиотека.
# Карантин r3_stream.c и r3_core_strncpy.c живёт в godminer, сюда не копируется.
# kuzn_* в дереве, в LIB_SRC не входит: нет сборки под слабые ядра.
# lz4/lzjb2 остаются в godminer, пока нет прогона.
# Канон: docs/канон.md
# make -C /path/to/R3-lib
# make -C /path/to/R3-lib ARCH=x86_64
# В приложении: gcc -fPIC app.c -I/path/to/R3-lib/src -L/path/to/R3-lib -l:libr3_x86_64.so

ARCH  ?= $(shell uname -m)
UNAME ?= $(shell uname -o)
PREFIX ?= /usr
DESTDIR ?=
CROSS_COMPILE ?=

ifeq ($(ARCH),armv7)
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

ifeq ($(UNAME),GNU/Linux)
CFLAGS += -D_GNU_SOURCE -U_FORTIFY_SOURCE -fno-stack-protector
CFLAGS += -D_BITS_STDIO_H
endif

ifeq ($(ARCH),aarch64)
LIB_SRC += src/sha256_arm.c src/aes_arm.c
else ifeq ($(ARCH),x86_64)
LIB_SRC += src/sha256_ni.c src/aes_ni.c
else
LIB_SRC += src/sha256.c
endif

LIB_SRC += \
	src/rsa.c src/der.c src/mpz.c src/hmac.c src/base64.c src/passwd.c src/crc32.c src/crc5.c \
	src/siphash.c \
	src/doc_id.c src/sdnv.c src/h128.c src/cbor.c src/uri_query.c \
	src/r3_core.c src/r3_runtime.c src/r3_dirent.c src/r3_sched.c src/r3_mutex.c src/r3_sem.c \
	src/r3_signal.c src/r3_stdio.c src/r3_stdlib.c src/r3_random.c src/r3_syslog.c src/r3_unistd.c \
	src/r3_socket.c src/r3_select.c src/r3_getline.c \
	src/r3_core_basename.c src/r3_core_ctype.c src/r3_core_locale.c \
	src/r3_core_strchr.c src/r3_core_strrchr.c src/r3_core_strstr.c src/r3_core_strspn.c src/r3_core_strcspn.c \
	src/r3_core_strncasecmp.c src/r3_core_strptime.c src/r3_core_perror.c \
	src/r3_core_strcpy.c src/r3_core_strcmp.c src/r3_core_strncmp.c src/r3_core_strlen.c \
	src/r3_core_memcpy.c src/r3_core_memset.c src/r3_core_memcmp.c src/r3_core_memmove.c \
	src/r3_core_memrchr.c src/r3_core_strnlen.c \
	src/r3_core_strftime.c src/r3_core_strtod.c src/r3_core_gmtime.c src/r3_core_time.c \
	src/r3_core_vsnprintf.c \
	src/async_queue.c src/json_schema.c \
	src/r3_slice.c src/r3_malloc.c src/r3_slist.c src/r3_slist_insert.c src/r3_gnode.c src/r3_tree.c src/r3_string.c src/r3_quark.c \
	src/r3_error.c src/r3_thread_pool.c src/r3_args.c src/r3_log.c \
	src/r3_eventfd.c src/r3_mapped.c src/r3_file.c \
	src/r3_getopt.c src/r3_utf8.c src/r3_swar.c \
	src/json.c src/yaml.c src/yaml_ish.c src/regex.c src/glob_match.c src/glob.c \
	src/shake256.c src/ml_kem.c

LIB_NAME   = r3_$(ARCH)
LIB_STATIC = lib$(LIB_NAME).a
LIB_SHARED = lib$(LIB_NAME).so
LIB_OBJECTS := $(LIB_SRC:.c=.o)

.PHONY: all shared static clean
all: shared static

shared: $(LIB_SHARED)
static: $(LIB_STATIC)

$(LIB_STATIC): $(LIB_OBJECTS)
	$(AR) rcs $@ $^
	$(RANLIB) $@

$(LIB_SHARED): $(LIB_OBJECTS)
	$(CC) -shared -o $@ $^ $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(LIB_OBJECTS) $(LIB_STATIC) $(LIB_SHARED)
