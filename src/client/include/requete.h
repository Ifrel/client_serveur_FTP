#ifndef REQUETE_H
#define REQUETE_H

#include "comm.h"

/**
 * @file requete.h
 * @brief Gestion des requêtes client pour le protocole FTP.
 *
 * Ce module définit les fonctions nécessaires à la construction, à la sérialisation,
 * à l'envoi et au traitement des requêtes et réponses entre le client et le serveur.
 */

// Déclaration anticipée pour éviter les inclusions circulaires
struct client_context_s;
typedef struct client_context_s client_context_t;

/** @brief Dossier local de stockage des fichiers téléchargés */
#define CLIENT_STORAGE_DIR "client_storage/"

/**
 * @brief Analyse une ligne de commande utilisateur et remplit la structure de requête.
 * @param line La ligne de commande saisie par l'utilisateur.
 * @param req Pointeur vers la structure request_t à remplir.
 * @return 0 en cas de succès, -1 si la commande est inconnue ou mal formatée.
 */
int parser_commande(char *line, request_t *req);

/**
 * @brief Sérialise une requête en format réseau (Big-endian).
 * @param req La requête à sérialiser.
 * @param buffer Le buffer de destination (doit être assez grand pour request_t).
 * @return Le nombre d'octets écrits ou -1 en cas d'erreur.
 */
ssize_t serialiser_requete(const request_t *req, void *buffer);

/**
 * @brief Envoie une requête au serveur via le socket.
 * @param fd Descripteur du socket de connexion.
 * @param req Pointeur vers la requête à envoyer.
 * @return Le nombre d'octets envoyés ou -1 en cas d'erreur.
 */
ssize_t envoyer_requete(int fd, const request_t *req);

/**
 * @brief Reçoit une réponse du serveur via le socket.
 * @param fd Descripteur du socket de connexion.
 * @param resp Pointeur vers la structure reponse_t à remplir.
 * @return 0 en cas de succès, -1 sinon.
 */
int recevoir_reponse(int fd, response_t *resp);

/**
 * @brief Traite la réponse reçue et effectue les actions nécessaires (ex: lecture de fichier).
 * @param context Le contexte du client, utilisé pour les opérations de lecture/écriture et de reconnexion.
 * @param resp La réponse reçue du serveur.
 * @param req La requête originale qui a généré cette réponse.
 */
void traiter_reponse(client_context_t *context, const response_t *resp, const request_t *req);

#endif // REQUETE_H
