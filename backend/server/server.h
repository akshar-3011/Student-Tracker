#ifndef SERVER_H
#define SERVER_H

/*
 * PORT — read from $PORT env var at runtime (Railway sets this).
 * Falls back to 8080 for local development.
 */
#define DEFAULT_PORT  8080
#define BUFFER_SIZE   16384   /* 16 KB — handles large POST bodies */
#define BACKLOG       64      /* Queue up to 64 pending connections */
#define MAX_THREADS   32      /* Thread pool cap                    */

int  get_port(void);          /* reads $PORT env var or returns DEFAULT_PORT */
int  create_server_socket(void);
int  bind_socket(int server_fd);
int  start_listening(int server_fd);
void handle_client(int client_fd);
void run_server(int server_fd);

#endif
