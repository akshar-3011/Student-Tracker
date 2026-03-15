#include "server.h"
#include "../http/http_parser.h"
#include "../router/router.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>

/* ── Pass client_fd to thread ── */
typedef struct { int client_fd; } ClientArgs;

/* ── Thread entry: handle one connection then exit ── */
static void *thread_handle_client(void *arg) {
    ClientArgs *ca = (ClientArgs *)arg;
    int client_fd  = ca->client_fd;
    free(ca);

    char    buffer[BUFFER_SIZE];
    ssize_t bytes_received;
    HttpRequest request;

    memset(buffer,   0, sizeof(buffer));
    memset(&request, 0, sizeof(request));

    bytes_received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received > 0) {
        if (parse_http_request(buffer, &request))
            route_request(client_fd, &request);
    }

    close(client_fd);
    return NULL;
}

/* Read $PORT env var — Railway sets this automatically */
int get_port(void) {
    const char *port_env = getenv("PORT");
    if (port_env && *port_env) {
        int p = atoi(port_env);
        if (p > 0 && p < 65536) return p;
    }
    return DEFAULT_PORT;
}

int create_server_socket(void) {
    int server_fd;
    int opt = 1;

    /* Ignore SIGPIPE so a client disconnect doesn't crash the server */
    signal(SIGPIPE, SIG_IGN);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("[SERVER] socket()"); return -1; }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("[SERVER] setsockopt()");
        close(server_fd);
        return -1;
    }
    printf("[SERVER] Socket created. fd=%d\n", server_fd);
    return server_fd;
}

int bind_socket(int server_fd) {
    struct sockaddr_in address;
    int port = get_port();

    memset(&address, 0, sizeof(address));
    address.sin_family      = AF_INET;
    address.sin_port        = htons(port);
    address.sin_addr.s_addr = INADDR_ANY;   /* bind to 0.0.0.0 — required by Railway */

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) == -1) {
        perror("[SERVER] bind()");
        return -1;
    }
    printf("[SERVER] Bound to 0.0.0.0:%d\n", port);
    return 0;
}

int start_listening(int server_fd) {
    int port = get_port();

    if (listen(server_fd, BACKLOG) == -1) {
        perror("[SERVER] listen()");
        return -1;
    }
    printf("\n");
    printf("╔══════════════════════════════════════════╗\n");
    printf("║     STUDENT TRACKER  —  v2.0             ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  URL  : http://0.0.0.0:%-5d             ║\n", port);
    printf("║  Mode : Multi-threaded (pthreads)        ║\n");
    printf("║  Press Ctrl+C to stop                    ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");
    return 0;
}

void run_server(int server_fd) {
    struct sockaddr_in client_addr;
    socklen_t          addr_len = sizeof(client_addr);
    long               count    = 0;

    printf("[SERVER] Waiting for connections...\n\n");

    while (1) {
        int client_fd = accept(server_fd,
                               (struct sockaddr*)&client_addr,
                               &addr_len);
        if (client_fd == -1) {
            if (errno == EINTR) continue;
            perror("[SERVER] accept()");
            continue;
        }
        count++;

        ClientArgs *ca = malloc(sizeof(ClientArgs));
        if (!ca) { close(client_fd); continue; }
        ca->client_fd = client_fd;

        pthread_t      tid;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

        if (pthread_create(&tid, &attr, thread_handle_client, ca) != 0) {
            perror("[SERVER] pthread_create()");
            free(ca);
            close(client_fd);
        }
        pthread_attr_destroy(&attr);

        printf("[SERVER] Connection #%ld from %s\n",
               count, inet_ntoa(client_addr.sin_addr));
    }
}
