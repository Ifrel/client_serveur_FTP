#ifndef UTILITAIRES_H
#define UTILITAIRES_H

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* couleurs terminal ANSI pour les logs */
#define COLOR_RESET "\033[0m"
#define COLOR_INFO "\033[33m"  /* jaune/orange */
#define COLOR_DEBUG "\033[36m" /* cyan */
#define COLOR_ERROR "\033[31m" /* rouge */

/**
 * @brief Fichier global utilisé pour stocker les logs.
 */
static FILE *g_log_file = NULL;

/**
 * @brief Initialise le système de journalisation.
 * @param filename Nom du fichier où écrire les logs.
 */
static inline void log_init(const char *filename) {
    g_log_file = fopen(filename, "a");
}

/**
 * @brief Récupère l'heure courante formatée pour les logs.
 * @return Une chaîne de caractères contenant l'horodatage.
 */
static inline const char *log_time() {
    static char buffer[64];
    time_t now   = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", t);
    return buffer;
}

/**
 * @brief Fonction interne de gestion des logs (affichage console et écriture fichier).
 * @param level Libellé du niveau de log (INFO, DEBUG, ERROR).
 * @param color Code couleur ANSI pour la console.
 * @param file Nom du fichier source générant le log.
 * @param line Numéro de ligne source générant le log.
 * @param stream Flux de sortie console (stdout ou stderr).
 * @param fmt Format du message (style printf).
 * @param ... Arguments variables pour le format.
 */
static inline void log_internal(const char *level, const char *color, const char *file, int line, FILE *stream, const char *fmt, ...) {
    va_list args;

    /* Affichage console avec couleur */
    if (strcmp(level, "DEBUG") == 0)
        fprintf(g_log_file, "[%s] [%s] [%s:%d] ", log_time(), level, file, line);
    else
        fprintf(stream, "%s[%s] ", color, level);

    va_start(args, fmt);
    vfprintf(stream, fmt, args);
    va_end(args);
    fprintf(stream, "%s", COLOR_RESET);
    fflush(stream);

    /* Écriture dans le fichier log sans couleur */
    if (g_log_file) {
        fprintf(g_log_file, "[%s] [%s] [%s:%d] ", log_time(), level, file, line);
        va_start(args, fmt);
        vfprintf(g_log_file, fmt, args);
        va_end(args);
        fflush(g_log_file);
    }
}

/**
 * @brief Ferme proprement le fichier de log.
 */
static inline void log_close() {
    if (g_log_file) {
        fclose(g_log_file);
        g_log_file = NULL;
    }
}

/**
 * @brief Macros utilitaires pour simplifier l'appel aux logs.
 */
#define LOG_INFO(fmt, ...) log_internal("INFO", COLOR_INFO, __FILE__, __LINE__, stdout, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) log_internal("ERROR", COLOR_ERROR, __FILE__, __LINE__, stderr, fmt, ##__VA_ARGS__)

#ifndef NDEBUG
#define LOG_DEBUG(fmt, ...) log_internal("DEBUG", COLOR_DEBUG, __FILE__, __LINE__, stdout, fmt, ##__VA_ARGS__)
#else
#define LOG_DEBUG(fmt, ...)
#endif

#endif // UTILITAIRES_H
