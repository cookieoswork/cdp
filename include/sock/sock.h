#ifndef SOCK_H
#define SOCK_H

#include <sys/types.h>

int sock_socket_create(const char *socket_path, int backlog);

pid_t sock_startup(const char *client, const char *socket_path, int socket_fd);

#endif
