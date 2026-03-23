#ifndef COMM_H
#define COMM_H

#include "csapp.h"

/**
 * @file comm.h
 * @brief Définitions communes pour le protocole FTP personnalisé.
 *
 * Ce fichier définit les structures de données et les constantes partagées
 * entre le client et le serveur.
 */

#define TRUE 1
#define FALSE 0

#define MAX_FILENAME 256
#define MAX_NAME_LEN 256
#define MAX_MSG 512
#define MAX_USER 64
#define MAX_PASS 64

// Couleurs pour les messages dans le terminal
#define RESET "\033[0m"
#define BOLD "\033[1m"
#define CYAN "\033[36m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define RED "\033[31m"

/// @brief Port d'écoute par défaut du serveur FTP
#define PORT_ECOUTE_SERVEUR 2121

/**
 * @enum typereq_t
 * @brief Types de requêtes supportés par le protocole.
 */
typedef enum {
    GET,   // Télécharger un fichier distant
    PUT,   // Téléverser un fichier local
    LS,    // Lister les fichiers distants
    RM,    // Supprimer un fichier distant
    LOGIN, // Authentification utilisateur
    BYE,   // Fin de session
    PWD,   // Afficher le répertoire courant distant
    CD,     // Changer de répertoire distant
    MKDIR,  // Créer un répertoire distant
    ADDER,  // Addition de nombres (ex: adder ?3&5&2)
    ADDUSER // Ajouter un utilisateur (admin only)
} typereq_t;

/**
 * @struct request_t
 * @brief Structure formatée pour les requêtes client.
 */
typedef struct {
    typereq_t type;              // Type de la requête
    char fichier[MAX_FILENAME];  // Nom du fichier concerné
    uint32_t taille;             // Taille du fichier (pour PUT)
    char utilisateur[MAX_USER];  // Nom d'utilisateur (pour LOGIN)
    char mot_de_passe[MAX_PASS]; // Mot de passe (pour LOGIN)
    uint32_t offset;             // Offset pour reprise de transfert
} request_t;

//TODO: A MODIFIER SELON LE CODE SERVEUR (le code actuel sert à tester le client)
/**
 * @enum typeresp_t
 * @brief Codes de réponse du serveur.
 */
typedef enum {
    REP_OK,             // Succès
    REP_FILE_NOT_FOUND, // Fichier non trouvé
    REP_ERR,            // Erreur générique
    REP_AUTH_FAILED,    // Échec d'authentification
    REP_READY_PUT       // Prêt à recevoir (pour PUT)
} typeresp_t;

//TODO: A MODIFIER SELON LE CODE SERVEUR (le code actuel sert à tester le client)
/**
 * @struct reponse_t
 * @brief Structure formatée pour les réponses serveur.
 */
typedef struct {
    typeresp_t code;       // Code de retour
    uint32_t filesize;     // Taille des données associées
    char message[MAX_MSG]; // Message textuel informatif
} reponse_t;

/*  FONCTIONS COMMUNES  */

/**
 * @brief Initialise une nouvelle structure request_t avec des valeurs 0 par défaut .
 * @param req Pointeur vers la requête à initialiser.
 */
static inline void init_requete(request_t *req) {
    memset(req, 0, sizeof(request_t));
}

/**
 * @brief Désérialise une requête reçue du réseau.
 * @param buffer Le buffer contenant la requête sérialisée.
 * @param req Pointeur vers la structure request_t à remplir.
 * @return Le nombre d'octets lus ou -1 en cas d'erreur.
 */
static inline ssize_t deserialiser_requete(const void *buffer, request_t *req) {
    const uint8_t *buf = (const uint8_t *) buffer;
    size_t offset      = 0;

    uint32_t type_net;
    memcpy(&type_net, buf + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    req->type = (typereq_t) ntohl(type_net);

    memcpy(req->fichier, buf + offset, MAX_FILENAME);
    offset += MAX_FILENAME;

    uint32_t size_net;
    memcpy(&size_net, buf + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    req->taille = ntohl(size_net);

    memcpy(req->utilisateur, buf + offset, MAX_USER);
    offset += MAX_USER;

    memcpy(req->mot_de_passe, buf + offset, MAX_PASS);
    offset += MAX_PASS;

    uint32_t off_net;
    memcpy(&off_net, buf + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    req->offset = ntohl(off_net);

    return (ssize_t) offset;
}


//TODO: A MODIFIER SELON LE CODE SERVEUR (le code actuel sert à tester le client)
/**
 * @brief Initialise une nouvelle structure reponse_t avec des valeurs 0 par défaut.
 * @param resp Pointeur vers la réponse à initialiser.
 */
static inline void init_reponse(reponse_t *resp) {
    memset(resp, 0, sizeof(reponse_t));
}


//TODO: A MODIFIER SELON LE CODE SERVEUR (le code actuel sert à tester le client)
/**
 * @brief Désérialise une réponse reçue du réseau.
 * @param buffer Le buffer contenant la réponse sérialisée.
 * @param resp Pointeur vers la structure reponse_t à remplir.
 * @return Le nombre d'octets lus ou -1 en cas d'erreur.
 */
static inline ssize_t deserialiser_reponse(const void *buffer, reponse_t *resp) {
    const uint8_t *buf = (const uint8_t *) buffer;
    size_t offset      = 0;

    uint32_t code_net;
    memcpy(&code_net, buf + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    resp->code = (typeresp_t) ntohl(code_net);

    uint32_t size_net;
    memcpy(&size_net, buf + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    resp->filesize = ntohl(size_net);

    memcpy(resp->message, buf + offset, MAX_MSG);
    offset += MAX_MSG;

    return (ssize_t) offset;
}
typedef struct
{
    typereq_t type;  // Le type de commande
    char file[MAXLINE];      // Nom du fichier concerné (si applicable)
    uint32_t taille; // Taille associée (utilisée pour PUT)
} request_t;

typedef enum
{
    OK,
    NOT_FOUND,
    UNKOWN_ERR

} typeresp_t;

typedef struct
{
    typeresp_t code;
    uint32_t filesize;
} response_t;

#endif // COMM_H
