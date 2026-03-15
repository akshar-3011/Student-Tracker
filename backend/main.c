#include <stdio.h>
#include <stdlib.h>
#include "server/server.h"
#include "middleware/middleware.h"

int main(void) {
    int server_fd;

    printf("Student Tracker v2.0 - Starting\n");
    printf("Port     : %d\n",   get_port());
    printf("Data dir : %s\n\n", getenv("DATA_DIR") ? getenv("DATA_DIR") : "../data");

    middleware_init();

    server_fd = create_server_socket();
    if (server_fd == -1) {
        fprintf(stderr, "[FATAL] Could not create socket.\n");
        return EXIT_FAILURE;
    }

    if (bind_socket(server_fd) == -1) {
        fprintf(stderr, "[FATAL] Could not bind port %d.\n", get_port());
        return EXIT_FAILURE;
    }

    if (start_listening(server_fd) == -1) {
        fprintf(stderr, "[FATAL] Could not listen.\n");
        return EXIT_FAILURE;
    }

    run_server(server_fd);
    return EXIT_SUCCESS;
}
