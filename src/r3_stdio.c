#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <limits.h>
#include <unistd.h>

/* r3_stdio.c — format + write only; no stdin/stdout objects */

static inline size_t r3_vsn_written(int n, size_t bufsz)
{
	if (n <= 0 || bufsz == 0) return 0;
	if ((size_t)n >= bufsz) return bufsz - 1;
	return (size_t)n;
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
	va_list ap; va_start(ap, fmt);
	int n = vsnprintf(buf, size, fmt, ap);
	va_end(ap);
	return n;
}

int vsprintf(char *buf, const char *fmt, va_list ap) {
	return vsnprintf(buf, (size_t)INT_MAX, fmt, ap);
}

int sprintf(char *buf, const char *fmt, ...)
{
	va_list ap; va_start(ap, fmt);
	int n = vsnprintf(buf, (size_t)INT_MAX, fmt, ap);
	va_end(ap);
	return n;
}

int vdprintf(int fd, const char *fmt, va_list ap)
{
	char b[BUFSIZ];
	int n = vsnprintf(b, sizeof b, fmt, ap);
	size_t wr = r3_vsn_written(n, sizeof b);
	if (wr && write(fd, b, wr) < 0) return -1;
	return n < 0 ? -1 : (int)wr;
}

int dprintf(int fd, const char *fmt, ...)
{
	va_list ap; va_start(ap, fmt);
	int n = vdprintf(fd, fmt, ap);
	va_end(ap);
	return n;
}
/* Атрибут weak говорит линкеру: "Используй меня только в том случае, 
   если в других линкуемых файлах .o никто не объявил printf заново" */
__attribute__((weak))
int printf(const char *fmt, ...)
{
	va_list ap; va_start(ap, fmt);
	int n = vdprintf(STDOUT_FILENO, fmt, ap);
	va_end(ap);
	return n;
}
#if 0
// \see net_printf.c -- перенаправдение вывода printf/puts/putchar в MCP сервис
int puts(const char *s)
{
	if (!s) return EOF;
	const char *p = s;
	while (*p) p++;
	size_t len = (size_t)(p - s);
	if (len && write(STDOUT_FILENO, s, len) != (ssize_t)len) return EOF;
	char nl = '\n';
	if (write(STDOUT_FILENO, &nl, 1) != 1) return EOF;
	return 0;
}

int putchar(int c)
{
	unsigned char ch = (unsigned char)c;
	if (write(STDOUT_FILENO, &ch, 1) != 1) return EOF;
	return c;
}
#endif