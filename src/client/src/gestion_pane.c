#include "gestion_pane.h"

#include "client_core.h"
#include "comm.h"
#include "log.h"

/// @brief Fichier pour sauvegarder les informations des fichiers en échec de teléchargement
/// @note Ce fichier est utilisé pour stocker les noms et les tailles (offset) des fichiers qui n'ont pas pu être téléchargés correctement, afin de
/// permettre une tentative de téléchargement ultérieure.
static const char *FILE_FAILED_DOWNLOAD = "failed_downloads.txt";

/// @brief Tableau dynamique pour suivre les fichiers en cours de téléchargement et leurs offsets respectifs, permettant de reprendre les
/// téléchargements interrompus.
static file_download_t *Tableau_telechargement = NULL;
static int nb_telechargements                  = 0;

int charger_tableau_telechargement() {
    char path[MAX_PATH_LEN];
    snprintf(path, sizeof(path), "%s%s", CLIENT_STORAGE_DIR, FILE_FAILED_DOWNLOAD);
    FILE *fp = fopen(path, "r");
    if (!fp) {
        if (errno == ENOENT) {
            // Fichier n'existe pas, créer un tableau vide
            Tableau_telechargement = NULL;
            nb_telechargements     = 0;
            return 0;
        }
        LOG_ERROR("Impossible d'ouvrir %s pour charger les échecs: %s\n", path, strerror(errno));
        return -1;
    }

    // Lire chaque ligne du fichier et remplir le tableau de téléchargement
    char line[MAX_FILENAME + 32];
    while (fgets(line, sizeof(line), fp)) {
        char filename[MAX_FILENAME];
        uint32_t offset;
        size_t filesize;
        if (sscanf(line, "%s %u %zu", filename, &offset, &filesize) == 3) {
            file_download_t fd;
            strncpy(fd.filename, filename, MAX_FILENAME - 1);
            fd.offset              = offset;
            fd.filesize            = filesize;
            Tableau_telechargement = realloc(Tableau_telechargement, (nb_telechargements + 1) * sizeof(file_download_t));
            if (!Tableau_telechargement) {
                LOG_ERROR("Erreur d'allocation mémoire pour le tableau de téléchargement\n");
                fclose(fp);
                return -1;
            }
            Tableau_telechargement[nb_telechargements++] = fd;
        }
    }
    fclose(fp);
    return 0;
}

int enregistrer_echec_telechargement(const char *filename, uint32_t offset, size_t filesize) {
    file_download_t fichier;
    strncpy(fichier.filename, filename, MAX_FILENAME - 1);
    fichier.offset   = offset;
    fichier.filesize = filesize;

    Tableau_telechargement = realloc(Tableau_telechargement, (nb_telechargements + 1) * sizeof(file_download_t));
    if (!Tableau_telechargement) {
        LOG_ERROR("Erreur d'allocation mémoire pour le tableau de téléchargement\n");
        return -1;
    }
    Tableau_telechargement[nb_telechargements++] = fichier;

    // Sauvegarde immédiate sur disque pour la résilience
    miseAjour_fichier_echec_telechargement();

    return 0;
}

file_download_t *obtenir_infos_fichier(char *filename) {
    if (nb_telechargements == 0)
        return NULL;
    else {
        for (int i = 0; i < nb_telechargements; i++) {
            if (strcmp(Tableau_telechargement[i].filename, filename) == 0)
                return &Tableau_telechargement[i];
        }
        return NULL;
    }
}

int miseAjour_fichier_echec_telechargement() {
    char path[MAX_PATH_LEN];
    snprintf(path, sizeof(path), "%s%s", CLIENT_STORAGE_DIR, FILE_FAILED_DOWNLOAD);
    FILE *fp = fopen(path, "w");
    if (!fp) {
        LOG_ERROR("Impossible d'ouvrir %s pour enregistrer l'échec: %s\n", path, strerror(errno));
        return -1;
    }
    for (int i = 0; i < nb_telechargements; i++) {
        if (Tableau_telechargement[i].offset == Tableau_telechargement[i].filesize) {
            // Si le téléchargement est complet, on peut supprimer l'entrée du tableau
            // en ignorant cette entrée lors de la réécriture du fichier
            continue;
        } else {
            fprintf(fp,
                    "%s %lu %zu\n",
                    Tableau_telechargement[i].filename,
                    (unsigned long) Tableau_telechargement[i].offset,
                    Tableau_telechargement[i].filesize);
        }
    }
    fclose(fp);

    return 0;
}