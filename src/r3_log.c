/*! \brief система сбора сообщений — default всегда fprintf(stderr)
 *
 * Контракт:
 *  - g_log / g_logv → domain handlers (если есть) + default handler
 *  - default = g_log_default_handler → fprintf(stderr) + fflush
 *  - g_progress(domain, t_sec, max, msg): max<=0 → "t_sec s msg"; иначе "frac/max msg"
 *  - MCP может заменить default через g_log_set_default_handler; вернуть
 *    g_log_default_handler в mcp_tools_fini
 */
#include <glib.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <string.h>

typedef struct _GLogDomain	GLogDomain;
typedef struct _GLogHandler	GLogHandler;

struct _GLogDomain {
	char		*log_domain;
	GLogLevelFlags	 fatal_mask;
	GLogHandler	*handlers;
	GLogDomain	*next;
};

struct _GLogHandler {
	unsigned	 id;
	GLogLevelFlags	 log_level;
	GLogFunc	 log_func;
	void		*data;
	GDestroyNotify	 destroy;
	GLogHandler	*next;
};

static GLogDomain *log_domains = NULL;
static volatile int handler_unique_id = 0;

/* ---- default handler (never silent on bare metal / e9pro CLI) ---- */

void g_log_default_handler(const char *log_domain, GLogLevelFlags log_level,
			   const char *message, void *unused_data)
{
	(void)unused_data;
	const char *lvl = "msg";
	if (log_level & G_LOG_LEVEL_ERROR)	lvl = "error";
	else if (log_level & G_LOG_LEVEL_CRITICAL) lvl = "critical";
	else if (log_level & G_LOG_LEVEL_WARNING)  lvl = "warning";
	else if (log_level & G_LOG_LEVEL_MESSAGE)  lvl = "message";
	else if (log_level & G_LOG_LEVEL_INFO)	  lvl = "info";
	else if (log_level & G_LOG_LEVEL_DEBUG)	  lvl = "debug";

	/* stderr: не смешивать с NDJSON на stdout (mcp stdio) */
	fprintf(stderr, "%s[%s]: %s%s",
		log_domain && log_domain[0] ? log_domain : "GLib",
		lvl,
		message ? message : "",
		(message && message[0] && message[strlen(message) - 1] == '\n')
			? "" : "\n");
	fflush(stderr);
}

static GLogFunc default_log_func = g_log_default_handler;
static void    *default_log_data = NULL;

GLogFunc g_log_set_default_handler(GLogFunc log_func, void *user_data)
{
	GLogFunc prev = default_log_func;
	default_log_func = log_func ? log_func : g_log_default_handler;
	default_log_data = user_data;
	return prev;
}

unsigned g_log_set_handler(const char *log_domain, GLogLevelFlags log_levels,
			   GLogFunc log_func, void *user_data)
{
	if (!log_domain)
		log_domain = "";
	GLogDomain *domain = log_domains;
	while (domain) {
		if (strcmp(log_domain, domain->log_domain) == 0)
			break;
		domain = domain->next;
	}
	if (!domain) {
		domain = g_slice_new0(GLogDomain);
		domain->log_domain = g_strdup(log_domain);
		domain->next = log_domains;
		log_domains = domain;
	}
	GLogHandler *handler = g_slice_new0(GLogHandler);
	handler->data = user_data;
	handler->log_func = log_func;
	handler->log_level = log_levels;
	handler->id = (unsigned)atomic_fetch_add((atomic_int *)&handler_unique_id, 1);
	handler->next = domain->handlers;
	domain->handlers = handler;
	return handler->id;
}

/*! \brief progress: fraction = время от старта (сек) или доля; _max==0 → неизвестен total */
void g_progress(const char *log_domain, float fraction, float _max,
		const char *message)
{
	if (_max <= 0.0f)
		g_log(log_domain, G_LOG_LEVEL_MESSAGE, "%.2fs %s",
		      (double)fraction, message ? message : "");
	else
		g_log(log_domain, G_LOG_LEVEL_MESSAGE, "%.2f/%.2f %s",
		      (double)fraction, (double)_max, message ? message : "");
}

void g_logv(const char *log_domain, GLogLevelFlags log_level,
	    const char *format, va_list argv)
{
	char buffer[BUFSIZ];
	int n;

	if (!format)
		format = "";
	n = vsnprintf(buffer, sizeof buffer, format, argv);
	if (n < 0)
		buffer[0] = '\0';
	else if ((size_t)n >= sizeof buffer)
		buffer[sizeof buffer - 1] = '\0';

	/* 1) domain-specific handlers (MCP, JSON_RPC, …) */
	if (log_domain) {
		GLogDomain *domain = log_domains;
		while (domain) {
			if (strcmp(log_domain, domain->log_domain) == 0)
				break;
			domain = domain->next;
		}
		if (domain) {
			GLogHandler *handler = domain->handlers;
			while (handler) {
				if (handler->log_func &&
				    (handler->log_level == 0 ||
				     (handler->log_level & log_level)))
					handler->log_func(log_domain, log_level,
							  buffer, handler->data);
				handler = handler->next;
			}
		}
	}

	/* 2) default — всегда, иначе CLI «молчит» */
	if (default_log_func)
		default_log_func(log_domain, log_level, buffer, default_log_data);
}

void g_log(const char *log_domain, GLogLevelFlags log_level,
	   const char *format, ...)
{
	va_list args;
	va_start(args, format);
	g_logv(log_domain, log_level, format, args);
	va_end(args);
}
