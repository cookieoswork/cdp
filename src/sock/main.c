#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include <sock/sock.h>

int main(int argc, char **argv)
{
    const char *socket_path = NULL;
    const char *client = NULL;

    int auto_exec = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sock") == 0) {
            if (++i >= argc) {
                fprintf(stderr, "[sock] Missing socket path\n");
                return EXIT_FAILURE;
            }

            socket_path = argv[i];
        }
        else if (strcmp(argv[i], "--client") == 0) {
            if (++i >= argc) {
                fprintf(stderr, "[sock] Missing client executable\n");
                return EXIT_FAILURE;
            }

            client = argv[i];
        }
        else if (strcmp(argv[i], "--auto-exec") == 0) {
            auto_exec = 1;
        }
        else if (strcmp(argv[i], "--help") == 0) {
            printf(
                "Usage: sock --sock PATH --client PATH [OPTIONS]\n"
                "\n"
                "Options:\n"
                "  --sock PATH       Unix socket path\n"
                "  --client PATH     Display server executable\n"
                "  --auto-exec       Automatically launch display server\n"
                "  --help            Show this help\n"
            );

            return EXIT_SUCCESS;
        }
        else {
            fprintf(stderr, "[sock] Unknown argument: %s\n", argv[i]);
            return EXIT_FAILURE;
        }
    }

    if (!socket_path) {
        fprintf(stderr, "[sock] No socket specified\n");
        return EXIT_FAILURE;
    }

    if (!auto_exec)
        return EXIT_SUCCESS;

    if (!client) {
        fprintf(stderr, "[sock] No client executable specified\n");
        return EXIT_FAILURE;
    }

    int socket_fd = sock_socket_create(socket_path, 16);

    if (socket_fd < 0) {
        perror("[sock] Socket creation failed");
        return EXIT_FAILURE;
    }

    if (sock_startup(client, socket_path, socket_fd) < 0) {
        perror("[sock] Startup failed");
        close(socket_fd);
        return EXIT_FAILURE;
    }

    printf("[sock] Display server launched successfully\n");

    close(socket_fd);

    return EXIT_SUCCESS;
}