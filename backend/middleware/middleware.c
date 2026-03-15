#include "middleware.h"
#include <stdio.h>
#include <time.h>

/*
 * server_start_time
 * Recorded once when middleware_init() is called at startup.
 * Used to calculate uptime on every /api/system/stats request.
 */
static time_t server_start_time = 0;

/*
 * total_requests
 * Incremented once per incoming request inside run_middleware().
 * This gives us a live counter of all requests handled since startup.
 */
static long total_requests = 0;

/* ════════════════════════════════════════════════
 * middleware_init()
 * Called once in main.c before the server loop starts.
 * Records the server start time for uptime calculation.
 * ════════════════════════════════════════════════ */
void middleware_init(void) {
    server_start_time = time(NULL);
    printf("[MIDDLEWARE] Initialised. Logging active.\n");
}

/* ════════════════════════════════════════════════
 * run_middleware()
 * The single function the router calls for every request.
 * Add new middleware steps here — they run in order.
 * Returns 1 = proceed, 0 = block (for future auth middleware).
 * ════════════════════════════════════════════════ */
int run_middleware(const HttpRequest *request) {
    increment_request_counter();
    log_request(request);
    /* Future middleware steps go here:
     *   validate_request(request);
     *   check_auth(request);
     */
    return 1;
}

/* ════════════════════════════════════════════════
 * log_request()
 * Logs method and path for every incoming request.
 * This is the primary observability tool during development.
 * ════════════════════════════════════════════════ */
void log_request(const HttpRequest *request) {
    printf("[INFO] %s %s\n", request->method, request->path);
}

/* ════════════════════════════════════════════════
 * increment_request_counter()
 * Increments the global counter once per request.
 * ════════════════════════════════════════════════ */
void increment_request_counter(void) {
    total_requests++;
}

/* ════════════════════════════════════════════════
 * get_uptime_seconds()
 * Returns seconds elapsed since server_start_time.
 * ════════════════════════════════════════════════ */
long get_uptime_seconds(void) {
    if (server_start_time == 0) return 0;
    return (long)(time(NULL) - server_start_time);
}

/* ════════════════════════════════════════════════
 * get_total_requests()
 * Returns the total request count since startup.
 * ════════════════════════════════════════════════ */
long get_total_requests(void) {
    return total_requests;
}
