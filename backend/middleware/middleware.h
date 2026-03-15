#ifndef MIDDLEWARE_H
#define MIDDLEWARE_H

#include "../http/http_parser.h"

/*
 * Middleware layer — runs automatically on every request
 * between the router and the route handler.
 *
 * This is the single entry point. Add new middleware
 * functions here and call them from run_middleware().
 */

/* Initialise middleware state (call once at server startup) */
void middleware_init(void);

/*
 * run_middleware()
 * Called by the router before dispatching to any route handler.
 * Returns 1 if the request should proceed, 0 to block it.
 */
int run_middleware(const HttpRequest *request);

/* Individual middleware functions */
void log_request(const HttpRequest *request);
void increment_request_counter(void);

/* Metrics accessors — used by the stats route */
long     get_uptime_seconds(void);
long     get_total_requests(void);

#endif
