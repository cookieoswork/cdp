#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>

#include <sock/sock.h>

pid_t sock_startup(const char *client, const char *socket_path, int socket_fd)
{
    if (!client || !socket_path || socket_fd < 0) {
        errno = EINVAL;
        return -1;
    }

    int error_pipe[2];

    if (pipe2(error_pipe, O_CLOEXEC) < 0) {
        perror("[sock] pipe2");
        return -1;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("[sock] fork");
        close(error_pipe[0]);
        close(error_pipe[1]);
        return -1;
    }

    if (pid == 0) {
        close(error_pipe[0]);

        char fd_string[32];

        snprintf(fd_string, sizeof(fd_string), "%d", socket_fd);

        execl(
            client,
            client,
            "--sock",
            socket_path,
            "--sock-fd",
            fd_string,
            (char *)NULL
        );

        int child_errno = errno;

        write(error_pipe[1], &child_errno, sizeof(child_errno));

        _exit(127);
    }

    close(error_pipe[1]);

    int child_errno = 0;
    size_t received = 0;

    while (received < sizeof(child_errno)) {
        ssize_t n = read(
            error_pipe[0],
            (char *)&child_errno + received,
            sizeof(child_errno) - received
        );

        if (n < 0) {
            if (errno == EINTR)
                continue;

            perror("[sock] exec status");
            close(error_pipe[0]);
            waitpid(pid, NULL, 0);
            return -1;
        }

        if (n == 0)
            break;

        received += (size_t)n;
    }

    close(error_pipe[0]);

    if (received != 0) {
        waitpid(pid, NULL, 0);

        if (received == sizeof(child_errno))
            errno = child_errno;
        else
            errno = EIO;

        perror("[sock] exec");
        return -1;
    }

    printf("[sock] Started %s (PID %ld)\n",
           client, (long)pid);

    return pid;
}