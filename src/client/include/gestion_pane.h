#ifndef GESTION_PANE_H
#define GESTION_PANE_H
#include "comm.h"

typedef struct {
    char filename[MAX_FILENAME]; // Nom du fichier
    size_t offset;               // Taille déjà téléchargée (offset) < "filesize"
    size_t filesize;             // Taille totale du fichier
} file_download_t;

/**
 * @brief Initialise et cahrge le tableau de suivi des téléchargements échoués à partir du fichier FILE_FAILED_DOWNLOAD.
 * @return 0 en cas de succès, -1 en cas d'erreur de lecture ou d'allocation mémoire.
 * @note Cette fonction lit le fichier FILE_FAILED_DOWNLOAD, parse chaque ligne pour extraire le nom du fichier, l'offset, et la taille totale, et
 * remplit le tableau Tableau_telechargement avec ces informations. Si le fichier n'existe pas, elle crée un tableau vide.
 */
int charger_tableau_telechargement();

/**
 * @brief Enregistre les informations d'un fichier qui a échoué à se télécharger.
 * @param filename Le nom du fichier qui a échoué.
 * @param offset La taille déjà téléchargée (offset) pour ce fichier.
 * @param filesize La taille totale du fichier, utilisée pour déterminer si une reprise de téléchargement est possible.
 * @return 0 en cas de succès, -1 en cas d'erreur d'écriture.
 * @note Cette fonction ajoute une ligne au tableau des fichiers en echec de telechargement".
 */
int enregistrer_echec_telechargement(const char *filename, uint32_t offset, size_t filesize);

/**
 * @brief Recupere les informations d'un fichier s'il avait déja un début de traitement avant une pane
 * @param filename nom du fichier
 * @return NULL si pas trouver, l'adresse de file_download_t sinon
 */
file_download_t *obtenir_infos_fichier(char *filename);

/**
 * @brief Met à jour le fichier FILE_FAILED_DOWNLOAD
 * @return 0 en cas de succès, -1 en cas d'erreur d'écriture.
 * @note Réécrit tout le contenu non null de "Tableau_telechargement" dans le fichier
 */
int miseAjour_fichier_echec_telechargement();

#endif // GESTION_PANE_H