#ifndef CLIENT_CORE_H
#define CLIENT_CORE_H

#include "requete.h"

typedef struct {
    int clientfd;
    char user[MAX_USER];
    char path[MAX_NAME_LEN];
} client_context_t;

/**
 * @brief Initialise la connexion et le stockage local.
 * @param context Contexte du client à initialiser
 * @param argc Nombre d'arguments
 * @param argv Tableau d'arguments (argv[1] = host, argv[2] = port optionnel)
 * @return 0 si succès, -1 en cas d'erreur
 */
int client_initialiser(client_context_t *context, int argc, char **argv);

/**
 * @brief Gère l'authentification interactive.
 * @param context Contexte du client
 * @return 0 si succès, -1 en cas d'erreur
 */
int client_authentifier(client_context_t *context);

/**
 * @brief Lance la boucle interactive du client.
 * @param context Contexte du client
 */
void client_boucle_principale(client_context_t *context);

/**
 * @brief Nettoie les ressources.
 * @param context Contexte du client
 */
void client_terminer(client_context_t *context);

#endif
