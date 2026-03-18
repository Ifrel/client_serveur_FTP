#ifndef REQUETE_H
#define REQUETE_H

#include "global.h"
#include <csapp.h>

#define CLIENT_STORAGE_DIR "client_storage/" // Répertoire local pour stocker les fichiers téléchargés du serveur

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

/**
 * @brief Sérialise une structure request_t dans un buffer d'octets.
 * @param req Pointeur vers la requête à sérialiser.
 * @param buffer Buffer de destination.
 * @param buf_size Taille du buffer de destination.
 * @return Le nombre d'octets écrits ou -1 en cas d'erreur.
 */
int serialiser_requete(const request_t *req, uint8_t *buffer, size_t buf_size);

/**
 * @brief Désérialise un buffer d'octets dans une structure request_t.
 * @param buffer Buffer source contenant les données sérialisées.
 * @param buf_size Taille du buffer source.
 * @param req Pointeur vers la structure de destination.
 * @return 0 en cas de succès, -1 sinon.
 */
int deserialiser_requete(const uint8_t *buffer, size_t buf_size, request_t *req);

/**
 * @brief Envoie une requête sérialisée via un socket.
 * @param clientfd Descripteur du socket.
 * @param req Pointeur vers la requête à envoyer.
 * @return Nombre d'octets envoyés ou -1 en cas d'erreur.
 */
int envoyer_requete(int clientfd, const request_t *req);

/**
 * @brief Reçoit et désérialise une réponse serveur depuis un socket.
 * @param rio_buffer Pointeur vers la structure rio_t pour la lecture tamponnée.
 * @param resp Pointeur vers la structure reponse_t de destination.
 * @return 0 en cas de succès, -1 sinon.
 */
int recevoir_reponse(rio_t *rio_buffer, reponse_t *resp);

/**
 * @brief Alloue et initialise une nouvelle structure request_t.
 * @return Une structure request_t initialisée.
 */
request_t nouvelle_requete();

/**
 * @brief Traite la réponse reçue du serveur pour une requête donnée.
 * @param clientfd Descripteur du socket (pour lire les données supplémentaires si besoin).
 * @param rep Pointeur vers la réponse reçue.
 * @param requete_associee Pointeur vers la requête originale ayant généré cette réponse.
 */
void traiter_reponse(int clientfd, reponse_t *rep, request_t *requete_associee);

/**
 * @brief Libère les ressources allouées pour une structure request_t.
 * @param req Pointeur vers la requête à libérer.
 */
void liberer_requete(request_t *req);

/**
 * @brief Construit une structure request_t à partir de tokens de commande.
 * @param requete Tableau de chaînes de caractères (tokens).
 * @param req Pointeur vers la structure de destination.
 * @return 0 en cas de succès, -1 si la commande est invalide.
 */
int construire_requete(char **requete, request_t *req);

#endif // REQUETE_H
