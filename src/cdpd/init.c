#include <stdio.h>

#include <cdp/db.h>

#include "internal.h"

int cdpd_init(void)
{
    printf("[cdpd] Initializing display system...\n");

    if (db_initialize() < 0) {
        fprintf(stderr, "[cdpd] Failed to initialize libdb\n");
        return -1;
    }

    return 0;
}