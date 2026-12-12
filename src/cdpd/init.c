#include <stdio.h>
#include <errno.h>

#include <cdp/db.h>
#include "../display/framebuffer/framebuffer.h"

#include "internal.h"

int cdpd_init(void)
{
    printf("[cdpd] Initializing display system...\n");

    if (db_register_backend(&framebuffer_backend) < 0) {
        perror("[cdpd] Failed to register framebuffer backend");
        return -1;
    }

    if (db_select_backend("framebuffer") < 0) {
        perror("[cdpd] Failed to select framebuffer backend");
        return -1;
    }

    if (db_initialize() < 0) {
        perror("[cdpd] Failed to initialize libdb");
        return -1;
    }

    printf("[cdpd] Display system initialized\n");

    return 0;
}