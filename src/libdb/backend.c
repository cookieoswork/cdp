#include <stdio.h>
#include <string.h>
#include <errno.h>

#include <cdp/db.h>

#include "internal.h"

#define DB_MAX_BACKENDS 16

static DBBackend *db_backends[DB_MAX_BACKENDS];
static size_t db_backend_count;

DBBackend *db_active_backend = NULL;

int db_register_backend(DBBackend *backend)
{
    if (!backend || !backend->name || !*backend->name ||
        !backend->initialize || !backend->shutdown ||
        !backend->get_mode || !backend->create_buffer ||
        !backend->destroy_buffer || !backend->present) {
        errno = EINVAL;
        return -1;
    }

    if (db_initialized) {
        errno = EBUSY;
        return -1;
    }

    if (db_backend_count >= DB_MAX_BACKENDS) {
        errno = ENOSPC;
        return -1;
    }

    for (size_t i = 0; i < db_backend_count; i++) {
        if (strcmp(db_backends[i]->name, backend->name) == 0) {
            errno = EEXIST;
            return -1;
        }
    }

    db_backends[db_backend_count++] = backend;

    printf("[libdb] Registered backend: %s\n", backend->name);

    return 0;
}

int db_select_backend(const char *name)
{
    if (!name || !*name) {
        errno = EINVAL;
        return -1;
    }

    if (db_initialized) {
        errno = EBUSY;
        return -1;
    }

    for (size_t i = 0; i < db_backend_count; i++) {
        if (strcmp(db_backends[i]->name, name) == 0) {
            db_active_backend = db_backends[i];

            printf("[libdb] Selected backend: %s\n", name);

            return 0;
        }
    }

    errno = ENODEV;
    return -1;
}

DBBackend *db_get_backend(void)
{
    return db_active_backend;
}