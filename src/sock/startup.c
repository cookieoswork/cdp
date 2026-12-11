#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <sock/sock.h>

pid_t sock_startup(const char *client, const char *socket_path)
{
    if (!client || !socket_path) {
        errno = EINVAL;
        return -1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("[sock] fork");
        return -1;
    }

    if (pid == 0) {
        execl(
            client,
            client,
            "--sock",
            socket_path,
            (char *)NULL
        );

        perror("[sock] exec");
        _exit(127);
    }

    printf("[sock] Started %s (PID %ld)\n",
           client, (long)pid);

    return pid;
}