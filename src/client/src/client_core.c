#include "client_core.h"

#include "comm.h"
#include "gestion_pane.h"
#include "log.h"

#include <stdio.h>
#include <sys/stat.h>
#include <sys/time.h>

///@brief Affiche les commandes disponibles
static void afficher_aide() {
    printf("\n%s%s--- Commandes disponibles --- %s\n", BOLD, CYAN, RESET);

    printf("  %sls%s                            : %sLister les fichiers sur le serveur%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %scd <dossier>%s                  : %sChanger de répertoire%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %sget <fichier>%s                 : %sTélécharger un fichier du serveur%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %sput <fichier_local>%s           : %sTéléverser un fichier sur le serveur%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %srm <fichier>%s                  : %sSupprimer un fichier sur le serveur%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %spwd%s                           : %sVoir le dossier courant sur le serveur%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %sbye / quit%s                    : %sSe déconnecter et quitter%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %shelp / h%s                      : %sAfficher ce message%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %smkdir <dossier>%s               : %sCréer un dossier sur le serveur%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %sadder <?param1&param2...>%s     : %sfaire une addition de nombres (ex: adder ?3&5&2)%s\n", GREEN, RESET, YELLOW, RESET);
    printf("  %sadduser <username>&<password>%s : %sAjouter un utilisateur (admin only)%s\n", GREEN, RESET, YELLOW, RESET);

    printf("%s------------------------------%s\n\n", CYAN, RESET);
}

/**
 * @brief Lit une entrée utilisateur avec un timeout de 5 secondes
 * @param buf Buffer pour stocker l'entrée
 * @param max_len Taille maximale du buffer
 * @param label Message à afficher avant la saisie
 * @return 0 si succès, -1 si timeout ou erreur
 * @note Utilise select() pour implémenter le timeout sur stdin
 */
static int lire_entree_avec_timeout(char *buf, int max_len, const char *label) {
    struct timeval tv = {5, 0};
    fd_set readfds; // Ensemble de descripteurs pour select
    printf("%s", label);
    fflush(stdout);
    FD_ZERO(&readfds);              // Réinitialiser l'ensemble de descripteurs
    FD_SET(STDIN_FILENO, &readfds); // Ajouter stdin à l'ensemble
    // Attendre que l'utilisateur saisisse quelque chose ou que le timeout expire
    if (select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv) <= 0)
        return -1;
    Fgets(buf, max_len, stdin);
    buf[strcspn(buf, "\n")] = 0;
    return 0;
}

/**
 * @brief Gère le processus de téléversement d'un fichier vers le serveur
 * @param context Contexte du client
 * @param req Requête de type PUT contenant le nom du fichier à téléverser
 * @note Envoie le fichier en morceaux après avoir reçu une réponse positive du serveur
 * @return 0 si succès, -1 si erreur
 */
static int gerer_televersement(client_context_t *context, request_t *req) {
    response_t resp;
    // Attendre la réponse du serveur pour savoir s'il est prêt à recevoir le fichier
    if (recevoir_reponse(context->clientfd, &resp) == 0 && resp.code == READY_PUT) {
        LOG_INFO("Envoi de %s...\n", req->fichier);
        int fd = open(req->fichier, O_RDONLY, 0);
        if (fd < 0)
            return -1;

        struct timeval start, end;
        gettimeofday(&start, NULL);

        // Envoyer le fichier en morceaux de MAXBUF octets
        char f_buf[MAXBUF];
        ssize_t n_read;
        size_t total_sent = 0;
        while ((n_read = rio_readn(fd, f_buf, MAXBUF)) > 0) {
            rio_writen(context->clientfd, f_buf, (size_t) n_read);
            total_sent += n_read;
        }
        gettimeofday(&end, NULL);
        close(fd);

        if (recevoir_reponse(context->clientfd, &resp) == 0) {
            double duration = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
            double speed    = (duration > 0) ? (total_sent / 1024.0 / duration) : 0;
            printf("\n%sTransfer successfully complete.%s\n", GREEN, RESET);
            printf("%zu bytes sent in %.2f seconds (%.2f Kbytes/s).\n", total_sent, duration, speed);
            traiter_reponse(context, &resp, req);
        }
    }
    return 0;
}

int reconnection(client_context_t *context, const response_t *resp) {
    char *info = (char *) resp->message;
    char host[256];
    int port;
    if (sscanf(info, "%s:%d", host, &port) != 2) {
        LOG_ERROR("Format de redirection invalide: %s\n", info);
        return -1;
    }
    LOG_INFO("Redirection vers le serveur esclave %s:%d...\n", host, port);
    // Fermer l'ancienne connexion et mettre à jour le descripteur
    if (context->clientfd >= 0)
        Close(context->clientfd);

    context->clientfd = open_clientfd(host, port);
    if (context->clientfd < 0) {
        LOG_ERROR("Échec de la connexion au serveur esclave %s:%d\n", host, port);
        return -1;
    }
    LOG_INFO("Connexion réussie au serveur esclave %s:%d\n", host, port);

    // Après reconnexion, le client doit se ré-authentifier
    if (client_authentifier(context) < 0) {
        LOG_ERROR("Échec de l'authentification après reconnexion\n");
        return -1;
    }

    return 0;
}

int client_initialiser(client_context_t *context, int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <host> [port]\n", argv[0]);
        return -1;
    }
    char *host = argv[1];
    int port   = (argc > 2) ? atoi(argv[2]) : PORT_ECOUTE_SERVEUR;

    log_init("client.log");
    context->clientfd = open_clientfd(host, port);
    if (context->clientfd < 0) {
        LOG_ERROR("Connexion échouée à %s:%d\n", host, port);
        return -1;
    }

    // Initialiser les valeurs par défaut
    strncpy(context->user, "anonymous", MAX_USER);
    strncpy(context->path, "/", MAX_NAME_LEN);

    // Créer le dossier de stockage local s'il n'existe pas
    struct stat st = {0};
    if (stat(CLIENT_STORAGE_DIR, &st) == -1)
        mkdir(CLIENT_STORAGE_DIR, 0700);

    // Charger le tableau de suivi des téléchargements échoués
    if (charger_tableau_telechargement() < 0) {
        LOG_ERROR("Erreur lors du chargement du tableau de téléchargement\n");
        return -1;
    }

    return 0;
}

int client_authentifier(client_context_t *context) {
    // Lire le login et le mot de passe avec un timeout de 30 secondes
    char user[MAX_USER], pass[MAX_PASS];
    printf("%s\nBienvenue sur le serveur FTP (5s timeout)%s\n", CYAN, RESET);
    if (lire_entree_avec_timeout(user, MAX_USER, "Login: ") < 0)
        return -1;
    if (lire_entree_avec_timeout(pass, MAX_PASS, "Password: ") < 0)
        return -1;

    // Envoyer la requête de login au serveur
    request_t req;
    init_requete(&req);
    req.type = LOGIN;
    strncpy(req.utilisateur, user, MAX_USER - 1);
    strncpy(req.mot_de_passe, pass, MAX_PASS - 1);
    envoyer_requete(context->clientfd, &req);

    // Attendre la réponse du serveur
    response_t resp;
    if (recevoir_reponse(context->clientfd, &resp) == 0 && resp.code == OK) {
        printf("\n[%sSuccès%s] %s\n", GREEN, RESET, resp.message);
        strncpy(context->user, user, MAX_USER - 1);
        return 0;
    }
    printf("\n[%sÉchec%s] %s\n", RED, RESET, resp.message);
    return -1;
}

void client_boucle_principale(client_context_t *context) {
    char buf[MAXLINE];
    request_t req;
    response_t resp;
    afficher_aide();

    while (1) {
        // Afficher l'invite de commande avec le nom d'utilisateur et le chemin actuel en couleur
        printf("\033[36mFTP %s@%s> \033[0m", context->user, context->path);
        fflush(stdout);
        if (fgets(buf, MAXLINE, stdin) == NULL)
            break;
        if (buf[0] == '\n' || buf[0] == '\0')
            continue;
        if (strncmp(buf, "help", 4) == 0 || strncmp(buf, "h", 1) == 0) {
            afficher_aide();
            continue;
        }
        if (parser_commande(buf, &req) < 0)
            continue;
        if (req.type == BYE)
            break;
        if (envoyer_requete(context->clientfd, &req) < 0)
            break;

        if (req.type == PUT) {
            gerer_televersement(context, &req);
        } else {
            if (recevoir_reponse(context->clientfd, &resp) < 0)
                break;
            if ((req.type == CD || req.type == PWD) && resp.code == OK)
                strncpy(context->path, resp.message, MAX_NAME_LEN - 1);
            else
                traiter_reponse(context, &resp, &req);
        }
    }
}

void client_terminer(client_context_t *context) {
    // Mettre à jour le fichier des téléchargements échoués
    if (miseAjour_fichier_echec_telechargement() < 0) {
        LOG_ERROR("Erreur lors de la mise à jour du fichier des téléchargements échoués\n");
    }
    if (context->clientfd >= 0)
        Close(context->clientfd);
    log_close();
}
