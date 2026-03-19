#ifndef COMM_H
#define COMM_H
#include <cstdint>
#include <stdint.h>

/**
 * @enum typereq_t
 * @brief Types de requêtes supportés par le protocole client-serveur.
 */
typedef enum
{
    GET,   // Demander un fichier au serveur
    PUT,   // Envoyer un fichier au serveur
    LS,    // Lister les fichiers du répertoire courant du serveur
    BYE,   // Notifier la fin de la session
    DELETE // Supprimer un fichier sur le serveur
} typereq_t;

/**
 * @struct request_t
 * @brief Structure représentant une requête client.
 */
typedef struct
{
    typereq_t type;  // Le type de commande
    char *file;      // Nom du fichier concerné (si applicable)
    uint32_t taille; // Taille associée (utilisée pour PUT)
} request_t;

typedef enum
{
    OK,
    FILE_NOT_FOUND,
    UNKOWN_ERR

} typeresp_t;

typedef struct
{
    typeresp_t type;
    uint32_t filesize;
} response_t;

#endif // COMM_H
