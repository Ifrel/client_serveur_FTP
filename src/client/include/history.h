#ifndef HISTORY_H
#define HISTORY_H

#include <stddef.h>

#define MAX_HISTORY 50
#define MAX_LINE_LEN 4096

typedef struct {
    char lines[MAX_HISTORY][MAX_LINE_LEN];
    int count;
    int current_pos;
} history_t;

/**
 * @brief Initialise la structure d'historique.
 */
void history_init(history_t *h);

/**
 * @brief Lit une ligne depuis stdin avec support de l'historique (flèches).
 * @param h Pointeur vers la structure d'historique.
 * @param prompt La chaîne à afficher avant la saisie (invite).
 * @param buffer Buffer pour stocker la ligne résultante.
 * @param max_len Taille maximale du buffer.
 * @return Nombre de caractères lus, ou -1 en cas d'erreur ou d'EOF (Ctrl+D).
 */
int history_readline(history_t *h, const char *prompt, char *buffer, size_t max_len);

/**
 * @brief Ajoute une commande à l'historique.
 */
void history_add(history_t *h, const char *line);

#endif
