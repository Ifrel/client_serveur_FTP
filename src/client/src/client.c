#include "client_core.h"

/**
 * @file client.c
 * @brief Point d'entrée ultra-simplifié du client FTP.
 */

int main(int argc, char **argv) {
    client_context_t context;

    if (client_initialiser(&context, argc, argv) < 0) {
        exit(EXIT_FAILURE);
    }

    if (client_authentifier(&context) == 0) {
        client_boucle_principale(&context);
    }

    client_terminer(&context);
    return 0;
}
