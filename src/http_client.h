#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "glib.h"
#include <stddef.h>

/* Заголовки пишутся в стек, как http_peer_get в R3-tv:
 * METHOD uri HTTP/1.1, Host, Connection: close,
 * у POST ещё Content-Type и Content-Length.
 * Своей памяти на заголовок нет.
 *
 * GString запроса и ответа живут на нити. Первый вызов выделяет,
 * следующий перезаписывает. Освобождение — с нитью, не на каждый запрос.
 * host и url не NULL. resp не NULL. body при POST не NULL.
 */

GString *http_session_body(void);
GString *http_session_resp(void);

int http_get(GString *resp, const char *host, int port, const char *url);
int http_post(GString *resp, const char *host, int port, const char *url,
	      const char *content_type, const char *body, size_t body_len);

/* Тело внутри resp->str. Разделителя заголовков нет — NULL. */
const char *http_body(const GString *resp);

/* dst не NULL. s не NULL. Дописывает экранирование, свою память не берёт. */
void json_escape_append(GString *dst, const char *s, size_t n);

#endif
