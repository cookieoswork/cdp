#ifndef SOCK_H
#define SOCK_H

#include <sys/types.h>

pid_t sock_startup(const char *client, const char *socket_path);

#endif
