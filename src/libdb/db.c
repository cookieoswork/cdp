#include <stdio.h>
#include <errno.h>

#include <cdp/db.h>

#include "internal.h"

int db_initialized = 0;

int db_initialize(void)
{
    if (db_initialized) {
        errno = EALREADY;
        return -1;
    }

    if (!db_active_backend) {
        fprintf(stderr, "[libdb] No backend selected\n");
        errno = ENODEV;
        return -1;
    }

    printf("[libdb] Initializing backend: %s\n", db_active_backend->name);

    if (db_active_backend->initialize() < 0) {
        fprintf(stderr, "[libdb] Backend initialization failed: %s\n", db_active_backend->name);
        return -1;
    }

    db_initialized = 1;

    printf("[libdb] Initialized successfully\n");

    return 0;
}

void db_shutdown(void)
{
    if (!db_initialized)
        return;

    printf("[libdb] Shutting down backend: %s\n", db_active_backend->name);

    db_active_backend->shutdown();

    db_initialized = 0;
}