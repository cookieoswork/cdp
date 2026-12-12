#ifndef CDP_DB_H
#define CDP_DB_H

#include <stdint.h>
#include <stddef.h>

typedef struct DBMode {
    uint32_t width;
    uint32_t height;
    uint32_t refresh_rate;
} DBMode;

typedef struct DBBuffer {
    void *pixels;
    size_t size;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t bpp;
} DBBuffer;

typedef struct DBBackend {
    const char *name;
    int (*initialize)(void);
    void (*shutdown)(void);
    int (*get_mode)(DBMode *mode);
    int (*create_buffer)(DBBuffer *buffer);
    void (*destroy_buffer)(DBBuffer *buffer);
    int (*present)(DBBuffer *buffer);
} DBBackend;

int db_register_backend(DBBackend *backend);
int db_select_backend(const char *name);

int db_initialize(void);
void db_shutdown(void);

DBBackend *db_get_backend(void);

int db_get_mode(DBMode *mode);
int db_create_buffer(DBBuffer *buffer);
void db_destroy_buffer(DBBuffer *buffer);
int db_present(DBBuffer *buffer);

#endif