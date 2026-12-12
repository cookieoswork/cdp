#include <stdio.h>
#include <string.h>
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

int db_get_mode(DBMode *mode)
{
    if (!mode) {
        errno = EINVAL;
        return -1;
    }

    if (!db_initialized || !db_active_backend) {
        errno = ENODEV;
        return -1;
    }

    return db_active_backend->get_mode(mode);
}

int db_create_buffer(DBBuffer *buffer)
{
    if (!buffer) {
        errno = EINVAL;
        return -1;
    }

    if (!db_initialized || !db_active_backend) {
        errno = ENODEV;
        return -1;
    }

    memset(buffer, 0, sizeof(*buffer));

    if (db_active_backend->create_buffer(buffer) < 0) {
        memset(buffer, 0, sizeof(*buffer));
        return -1;
    }

    return 0;
}

void db_destroy_buffer(DBBuffer *buffer)
{
    if (!buffer) {
        errno = EINVAL;
        return;
    }

    if (!db_initialized || !db_active_backend) {
        errno = ENODEV;
        return;
    }

    db_active_backend->destroy_buffer(buffer);
}

int db_present(DBBuffer *buffer)
{
    if (!buffer) {
        errno = EINVAL;
        return -1;
    }

    if (!db_initialized || !db_active_backend) {
        errno = ENODEV;
        return -1;
    }

    return db_active_backend->present(buffer);
}