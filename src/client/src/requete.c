#include "requete.h"

#include "client_core.h"
#include "comm.h"
#include "csapp.h"
#include "global.h"
#include "log.h"

#include <arpa/inet.h>
#include <gestion_pane.h>
#include <sys/stat.h>
#include <sys/time.h>

/**
 * @brief Obtient la taille d'un fichier local.
 * @param path Chemin vers le fichier.
 * @return Taille du fichier en octets ou 0 en cas d'erreur.
 */
static uint32_t obtenir_taille_fichier(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0)
        return (uint32_t) st.st_size;
    return 0;
}

ssize_t serialiser_requete(const request_t *req, void *buffer) {
    uint8_t *buf  = (uint8_t *) buffer;
    size_t offset = 0;

    /* Type de requête (32-bit) */
    uint32_t type_net = htonl((uint32_t) req->type);
    memcpy(buf + offset, &type_net, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    /* Nom du fichier */
    memcpy(buf + offset, req->fichier, MAX_FILENAME);
    offset += MAX_FILENAME;

    /* Taille du fichier (32-bit) */
    uint32_t size_net = htonl(req->taille);
    memcpy(buf + offset, &size_net, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    /* Utilisateur */
    memcpy(buf + offset, req->utilisateur, MAX_USER);
    offset += MAX_USER;

    /* Mot de passe */
    memcpy(buf + offset, req->mot_de_passe, MAX_PASS);
    offset += MAX_PASS;

    /* Offset (32-bit) */
    uint32_t off_net = htonl(req->offset);
    memcpy(buf + offset, &off_net, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    return (ssize_t) offset;
}

int parser_commande(char *line, request_t *req) {
    char cmd[32];
    char arg1[MAX_FILENAME];
    char arg2[MAX_FILENAME];
    int n;

    init_requete(req);
    line[strcspn(line, "\n")] = 0; /* Supprimer le \n */

    n = sscanf(line, "%s %s %s", cmd, arg1, arg2);
    if (n <= 0)
        return -1;

    if (strcasecmp(cmd, "get") == 0) {
        if (n < 2)
            return -1;
        req->type = GET;
        strncpy(req->fichier, arg1, MAX_FILENAME - 1);
        // Verifier si le fichier existe dans la mémoire des échecs de téléchargement pour reprendre le téléversement
        file_download_t *f_info = obtenir_infos_fichier(req->fichier);
        if (f_info) {
            LOG_INFO("Reprise du téléversement de %s à partir de l'offset %u...\n", req->fichier, (uint32_t) f_info->offset);
            req->offset = f_info->offset;
            req->taille = f_info->filesize;
        } else {
            req->offset = 0;
            req->taille = 0; // Le client ne connait pas encore la taille du fichier distant, le serveur la renseignera dans la réponse
        }

    } else if (strcasecmp(cmd, "put") == 0) {
        if (n < 2)
            return -1;
        req->type = PUT;
        char local_path[MAX_PATH_LEN];
        snprintf(local_path, sizeof(local_path), "%s%s", CLIENT_STORAGE_DIR, arg1);

        req->taille = obtenir_taille_fichier(local_path);
        if (req->taille == 0) {
            req->taille = obtenir_taille_fichier(arg1);
        }

        strncpy(req->fichier, arg1, MAX_FILENAME - 1);
        if (req->taille == 0) {
            LOG_ERROR("Fichier local introuvable ou vide dans %s ou le répertoire courant: %s\n", CLIENT_STORAGE_DIR, arg1);
            return -1;
        }
    } else if (strcasecmp(cmd, "ls") == 0) {
        req->type = LS;
    } else if (strcasecmp(cmd, "rm") == 0) {
        if (n < 2)
            return -1;
        req->type = RM;
        strncpy(req->fichier, arg1, MAX_FILENAME - 1);
    } else if (strcasecmp(cmd, "login") == 0) {
        if (n < 3)
            return -1;
        req->type = LOGIN;
        strncpy(req->utilisateur, arg1, MAX_USER - 1);
        strncpy(req->mot_de_passe, arg2, MAX_PASS - 1);
    } else if (strcasecmp(cmd, "bye") == 0 || strcasecmp(cmd, "quit") == 0) {
        req->type = BYE;
    } else if (strcasecmp(cmd, "pwd") == 0) {
        req->type = PWD;
    } else if (strcasecmp(cmd, "cd") == 0) {
        if (n < 2)
            return -1;
        req->type = CD;
        strncpy(req->fichier, arg1, MAX_FILENAME - 1);
    } else if (strcasecmp(cmd, "mkdir") == 0) {
        if (n < 2)
            return -1;
        req->type = MKDIR;
        strncpy(req->fichier, arg1, MAX_FILENAME - 1);
    } else if (strcasecmp(cmd, "adder") == 0) {
        if (n < 2)
            return -1;
        req->type = ADDER;
        // Taitement de l'argument pour extraire les nombres à additionner (ex: adder ?3&5&2)
        char *sep = strchr(arg1, '?');
        if (!sep)
            return -1;

        // On vérifie juste le format basique ici
        strncpy(req->fichier, arg1, MAX_FILENAME - 1);
    } else if (strcasecmp(cmd, "adduser") == 0) {
        if (n < 2)
            return -1;
        char *sep = strchr(arg1, '&');
        if (!sep)
            return -1;
        *sep      = '\0';
        req->type = ADDUSER;
        strncpy(req->utilisateur, arg1, MAX_USER - 1);
        strncpy(req->mot_de_passe, sep + 1, MAX_PASS - 1);
    }

    else {
        LOG_ERROR("Commande inconnue: %s\n", cmd);
        return -1;
    }
    return 0;
}

ssize_t envoyer_requete(int fd, const request_t *req) {
    uint8_t buffer[sizeof(request_t)];
    ssize_t n = serialiser_requete(req, buffer);
    if (n < 0)
        return -1;
    return rio_writen(fd, buffer, (size_t) n);
}

int recevoir_reponse(int fd, response_t *resp) {
    uint8_t buffer[sizeof(response_t)];
    ssize_t n = rio_readn(fd, buffer, sizeof(response_t));
    if (n <= 0)
        return -1;
    deserialiser_response(buffer, resp);
    return 0;
}

void traiter_reponse(client_context_t *context, const response_t *resp, const request_t *req) {
    // Verification si demande de redrection vers un autre serveur esclave
    if (resp->code == REDIRECTION) {
        if (reconnection(context, resp) == -1) {
            LOG_ERROR("Échec de la reconnexion au serveur esclave\n");
        }
        return;
    }

    if (resp->code != OK && resp->code != READY_PUT) {
        LOG_ERROR("Serveur: %s %s\n", typerep_to_str(resp->code), resp->message );
        return;
    }

    if (req->type == GET && resp->code == OK) {
        char path[MAX_FILENAME + 64];
        snprintf(path, sizeof(path), "%s%s", CLIENT_STORAGE_DIR, req->fichier);

        int flags = O_WRONLY | O_CREAT;
        if (req->offset == 0) {
            flags |= O_TRUNC;
        }

        int file_fd = open(path, flags, 0644);
        if (file_fd < 0) {
            LOG_ERROR("Impossible de créer/ouvrir %s: %s\n", path, strerror(errno));
            return;
        }

        if (req->offset > 0) {
            if (lseek(file_fd, req->offset, SEEK_SET) == (off_t) -1) {
                LOG_ERROR("Erreur lseek sur %s: %s\n", path, strerror(errno));
                close(file_fd);
                return;
            }
        }

        struct timeval start, end;
        gettimeofday(&start, NULL);

        LOG_INFO("Téléchargement de %s (%u octets à partir de l'offset %u)...\n", req->fichier, resp->filesize, req->offset);
        char buffer[FILE_CHUNK_SIZE];
        uint32_t bytes_to_read = resp->filesize - req->offset;
        uint32_t total         = 0;
        ssize_t n;

        while (total < bytes_to_read) {
            size_t a_lire = (bytes_to_read - total < FILE_CHUNK_SIZE) ? (bytes_to_read - total) : FILE_CHUNK_SIZE;
            n             = rio_readn(context->clientfd, buffer, a_lire);
            if (n <= 0) {
                LOG_ERROR("Connexion interrompue pendant le téléchargement de %s\n", req->fichier);
                enregistrer_echec_telechargement(req->fichier, total + req->offset, resp->filesize);
                break;
            }
            Rio_writen(file_fd, buffer, (size_t) n);
            total += (uint32_t) n;
        }
        gettimeofday(&end, NULL);
        close(file_fd);

        if (total == bytes_to_read) {
            double duration = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
            double speed    = (duration > 0) ? (total / 1024.0 / duration) : 0;
            printf("\n%sTransfer successfully complete.%s\n", GREEN, RESET);
            printf("%u bytes received in %.2f seconds (%.2f Kbytes/s).\n", total, duration, speed);
        } else {
            LOG_INFO("Téléchargement interrompu à %u/%u octets.\n", total + req->offset, resp->filesize);
        }

    } else if (req->type == LS && resp->code == OK) {
        char buffer[MAXBUF];
        uint32_t total = 0;
        ssize_t n;
        printf("%sVos fichiers distants:%s\n\n", YELLOW, RESET);
        while (total < resp->filesize) {
            size_t a_lire = (resp->filesize - total < MAXBUF) ? (resp->filesize - total) : MAXBUF;
            n             = rio_readn(context->clientfd, buffer, a_lire);
            if (n <= 0)
                break;
            Rio_writen(STDOUT_FILENO, buffer, (size_t) n);
            total += (uint32_t) n;
        }
    } else if (resp->code == OK) {
        LOG_INFO("Succès: %s\n", resp->message);
    }
}
