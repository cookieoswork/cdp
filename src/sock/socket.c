#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <unistd.h>

#include <sock/sock.h>

int sock_socket_create(const char *socket_path, int backlog)
{
    if (!socket_path || !*socket_path || backlog <= 0) {
        errno = EINVAL;
        return -1;
    }

    size_t path_len = strlen(socket_path);

    if (path_len >= sizeof(((struct sockaddr_un *)0)->sun_path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd < 0) {
        perror("[sock] socket");
        return -1;
    }

    struct sockaddr_un addr = {0};

    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, socket_path, path_len + 1);

    socklen_t addr_len =
        offsetof(struct sockaddr_un, sun_path) + path_len + 1;

    if (bind(fd, (struct sockaddr *)&addr, addr_len) < 0) {
        perror("[sock] bind");
        close(fd);
        return -1;
    }

    if (chmod(socket_path, 0660) < 0) {
        perror("[sock] chmod");
        close(fd);
        unlink(socket_path);
        return -1;
    }

    if (listen(fd, backlog) < 0) {
        perror("[sock] listen");
        close(fd);
        unlink(socket_path);
        return -1;
    }

    printf("[sock] Created socket: %s\n", socket_path);
    printf("[sock] Listening (backlog: %d)\n", backlog);

    return fd;
}