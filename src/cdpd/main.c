#include <stdio.h>
#include <stdlib.h>

#include "internal.h"

int main(void)
{
    printf("[cdpd] CookieOS Display Server\n");

    if (cdpd_init() < 0) {
        fprintf(stderr, "[cdpd] Initialization failed\n");
        return EXIT_FAILURE;
    }

    printf("[cdpd] Running\n");

    cdpd_shutdown();

    return EXIT_SUCCESS;
}