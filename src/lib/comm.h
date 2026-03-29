#ifndef COMM_H
#define COMM_H

#include "colors.h"
#include "csapp.h"
#include "debug.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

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
#define MAX_PATH_LEN 4096
#define MAX_MSG 512
#define MAX_USER 64
#define MAX_PASS 64
#define FILE_CHUNK_SIZE 2048
#define ADDR_LEN 22

/// @brief Port d'écoute par défaut du serveur FTP
#define PORT_ECOUTE_SERVEUR 2121
#define PORT_ECOUTE_SLAVES 2026

/**
 * @enum typereq_t
 * @brief Types de requêtes supportés par le protocole.
 */
typedef enum {
    GET,           // Télécharger un fichier distant
    PUT,           // Téléverser un fichier local
    LS,            // Lister les fichiers distants
    RM,            // Supprimer un fichier distant
    LOGIN,         // Authentification utilisateur
    BYE,           // Fin de session
    PWD,           // Afficher le répertoire courant distant
    CD,            // Changer de répertoire distant
    MKDIR,         // Créer un répertoire distant
    ADDER,         // Addition de nombres (ex: adder ?3&5&2)
    ADDUSER,       // Ajouter un utilisateur (admin only)
    SLAVE_REGISTER // Un slave s'enregistre
} typereq_t;

/**
 * @struct request_t
 * @brief Structure formatée pour les requêtes client.
 */
typedef struct {
    typereq_t type;              // Type de la requête
    char fichier[MAX_FILENAME];  // Nom du fichier concerné
    uint32_t taille;               // Taille du fichier (pour PUT)
    char utilisateur[MAX_USER];  // Nom d'utilisateur (pour LOGIN)
    char mot_de_passe[MAX_PASS]; // Mot de passe (pour LOGIN)
    uint32_t offset;             // Offset pour reprise de transfert
} request_t;

/**
 * @enum typeresp_t
 * @brief Codes de réponse du serveur.
 */
typedef enum {
    OK,                   // Succès
    NOT_FOUND,            // Fichier ou dossier non trouvé
    AUTH_FAILED,          // Échec d'authentification
    AUTH_NEEDED,          // Authentification necessaire
    READY_PUT,            // Prêt à recevoir (pour PUT)
    REDIRECTION,          // Indique qu'il faut se déconnecter et se reconnecter à un slave
    RESSOURCE_UNVAILABLE, // Ressource non disponible (tous les esclaves sont occupés)
    UNKNOWN_ERR           // Erreur générique
} typeresp_t;

/**
 * @struct response_t
 * @brief Structure formatée pour les réponses serveur.
 */
typedef struct {
    typeresp_t code; // Code de retour
    uint32_t filesize; // Taille des données associées
    char message[MAX_MSG];
} response_t;

/*  FONCTIONS COMMUNES  */

static inline char *typereq_to_str(typereq_t trq) {
    switch (trq) {
        case GET:
            return "GET";
        case PUT:
            return "PUT";
        case LS:
            return "LS";
        case RM:
            return "RM";
        case LOGIN:
            return "LOGIN";
        case BYE:
            return "BYE";
        case PWD:
            return "PWD";
        case CD:
            return "CD";
        case MKDIR:
            return "MKDIR";
        case ADDER:
            return "ADDER";
        case ADDUSER:
            return "ADDUSER";
        case SLAVE_REGISTER:
            return "SLAVE_REGISTER";
    }
    return "";
}

static inline char *typerep_to_str(typeresp_t trp) {
    switch (trp) {
        case OK:
            return "OK";
        case NOT_FOUND:
            return "NOT_FOUND";
        case AUTH_FAILED:
            return "AUTH_FAILED";
        case AUTH_NEEDED:
            return "AUTH_NEEDED";
        case READY_PUT:
            return "READY_PUT";
        case REDIRECTION:
            return "REDIRECTION";
        case RESSOURCE_UNVAILABLE:
            return "RESSOURCE_UNVAILABLE";
        case UNKNOWN_ERR:
            return "UNKNOWN_ERR";
    }
    return "";
}

static inline void print_request(request_t *req) {
    fprintf(stderr, "req[%p]={\n", (void *) req);
    fprintf(stderr, "  type='%s'\n", typereq_to_str(req->type));
    fprintf(stderr, "  fichier='%s'\n", req->fichier);
    fprintf(stderr, "  taille='%u'\n", req->taille);
    fprintf(stderr, "  utilisateur='%s'\n", req->utilisateur);
    fprintf(stderr, "  mot_de_passe='%s'\n", req->mot_de_passe);
    fprintf(stderr, "  offset='%u'\n", req->offset);
    fprintf(stderr, "}\n");
}

static inline void print_response(response_t *rep) {
    fprintf(stderr, "rep[%p]={\n", (void *) rep);
    fprintf(stderr, "  code='%s'\n", typerep_to_str(rep->code));
    fprintf(stderr, "  filesize='%u'\n", rep->filesize);
    fprintf(stderr, "  message='%s'\n", rep->message);
    fprintf(stderr, "}\n");
}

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

/**
 * @brief Initialise une nouvelle structure response_t avec des valeurs 0 par défaut.
 * @param resp Pointeur vers la réponse à initialiser.
 */
static inline void init_response(response_t *resp) {
    memset(resp, 0, sizeof(response_t));
}

/**
 * @brief Désérialise une réponse reçue du réseau.
 * @param buffer Le buffer contenant la réponse sérialisée.
 * @param resp Pointeur vers la structure response_t à remplir.
 * @return Le nombre d'octets lus ou -1 en cas d'erreur.
 */
static inline ssize_t deserialiser_response(const void *buffer, response_t *resp) {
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

#endif // COMM_H
