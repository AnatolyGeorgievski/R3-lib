#include "http_client.h"

#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

static __thread GString *tl_body;
static __thread GString *tl_resp;

GString *http_session_body(void)
{
	if (!tl_body)
		tl_body = g_string_sized_new(4096);
	else
		g_string_truncate(tl_body, 0);
	return tl_body;
}

GString *http_session_resp(void)
{
	if (!tl_resp)
		tl_resp = g_string_sized_new(8192);
	else
		g_string_truncate(tl_resp, 0);
	return tl_resp;
}

static int write_full(int fd, const void *p, size_t n)
{
	const char *c = p;

	while (n) {
		ssize_t k = write(fd, c, n);

		if (k < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		c += k;
		n -= (size_t)k;
	}
	return 0;
}

static int http_exchange(GString *resp, const char *host, int port,
			 const char *method, const char *url,
			 const char *content_type, const char *body, size_t body_len)
{
	char hdr[1024];
	char portbuf[8];
	char buf[4096];
	struct addrinfo hints, *ai = NULL;
	int fd = -1, hn, n;

	g_string_truncate(resp, 0);
	snprintf(portbuf, sizeof portbuf, "%d", port);
	memset(&hints, 0, sizeof hints);
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_family = AF_INET;
	if (getaddrinfo(host, portbuf, &hints, &ai) != 0)
		return -1;
	fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
	if (fd < 0 || connect(fd, ai->ai_addr, ai->ai_addrlen) != 0) {
		if (fd >= 0)
			close(fd);
		freeaddrinfo(ai);
		return -1;
	}
	freeaddrinfo(ai);
	if (body) {
		hn = snprintf(hdr, sizeof hdr,
			      "%s %s HTTP/1.1\r\n"
			      "Host: %s\r\n"
			      "Connection: close\r\n"
			      "Content-Type: %s\r\n"
			      "Content-Length: %zu\r\n"
			      "\r\n",
			      method, url, host, content_type, body_len);
	} else {
		hn = snprintf(hdr, sizeof hdr,
			      "%s %s HTTP/1.1\r\n"
			      "Host: %s\r\n"
			      "Connection: close\r\n"
			      "Accept: */*\r\n"
			      "\r\n",
			      method, url, host);
	}
	if (hn < 0 || hn >= (int)sizeof hdr)
		goto fail;
	if (write_full(fd, hdr, (size_t)hn) != 0)
		goto fail;
	if (body && write_full(fd, body, body_len) != 0)
		goto fail;
	for (;;) {
		n = (int)read(fd, buf, sizeof buf);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		g_string_append_len(resp, buf, n);
	}
	close(fd);
	return resp->len ? 0 : -1;
fail:
	close(fd);
	return -1;
}

int http_get(GString *resp, const char *host, int port, const char *url)
{
	return http_exchange(resp, host, port, "GET", url, NULL, NULL, 0);
}

int http_post(GString *resp, const char *host, int port, const char *url,
	      const char *content_type, const char *body, size_t body_len)
{
	return http_exchange(resp, host, port, "POST", url, content_type, body, body_len);
}

const char *http_body(const GString *resp)
{
	const char *p = strstr(resp->str, "\r\n\r\n");

	return p ? p + 4 : NULL;
}

void json_escape_append(GString *dst, const char *s, size_t n)
{
	size_t i;

	for (i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];

		if (c == '"' || c == '\\') {
			g_string_append_c(dst, '\\');
			g_string_append_c(dst, (char)c);
		} else if (c == '\n') {
			g_string_append(dst, "\\n");
		} else if (c == '\r') {
			g_string_append(dst, "\\r");
		} else if (c == '\t') {
			g_string_append(dst, "\\t");
		} else if (c < 0x20) {
			char u[8];
			int k = snprintf(u, sizeof u, "\\u%04x", c);

			g_string_append_len(dst, u, k);
		} else {
			g_string_append_c(dst, (char)c);
		}
	}
}
