#include <stdio.h>
#include <cdp/db.h>
#include "internal.h"

void cdpd_shutdown(void)
{
    printf("[cdpd] Shutting down...\n");

    db_shutdown();

    printf("[cdpd] Shutdown complete\n");
}