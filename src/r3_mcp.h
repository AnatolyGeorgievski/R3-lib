// \file r3_mcp.h
#ifndef _R3_MCP_H
#define _R3_MCP_H

#include <glib.h>
#include <stdint.h>

typedef struct _MCP MCP_t;
MCP_t*   mcp_server_init(MCP_t* mcp, char* manifest);
GOptionGroup* mcp_tool_option_group(MCP_t *mcp, const char* name);
int      mcp_server_add_group_options(MCP_t* mcp, GOptionContext * opt_context, GOptionEntry* entries);
int      mcp_service(MCP_t *mcp);
GString* mcp_get_buffer(MCP_t* mcp);
void g_log_mcp_handler (const char *log_domain, GLogLevelFlags log_level, const char *message, void *);
void g_print_mcp_handler(const char *);// перенаправление вывода `g_print()`
#endif//_R3_MCP_H