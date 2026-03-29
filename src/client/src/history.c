#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

void history_init(history_t *h) {
    h->count       = 0;
    h->current_pos = 0;
    memset(h->lines, 0, sizeof(h->lines));
}

void history_add(history_t *h, const char *line) {
    if (line == NULL || strlen(line) == 0)
        return;

    // Ne pas ajouter si identique au précédent
    if (h->count > 0 && strcmp(h->lines[(h->count - 1) % MAX_HISTORY], line) == 0)
        return;

    strncpy(h->lines[h->count % MAX_HISTORY], line, MAX_LINE_LEN - 1);
    h->count++;
}

static void set_raw_mode(struct termios *orig) {
    struct termios raw;
    tcgetattr(STDIN_FILENO, orig);
    raw = *orig;
    // On conserve ISIG pour que les signaux comme SIGINT (Ctrl+C) fonctionnent
    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

static void restore_mode(struct termios *orig) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, orig);
}

// Utilitaires pour redessiner la ligne
static void refresh_line(const char *prompt, const char *buffer, int pos, int len) {
    // Revenir au début de la ligne, afficher le prompt + buffer, puis placer le curseur
    printf("\r\033[K%s%s", prompt, buffer);
    // Placer le curseur à la bonne position
    if (len - pos > 0) {
        printf("\033[%dD", len - pos);
    }
    fflush(stdout);
}

int history_readline(history_t *h, const char *prompt, char *buffer, size_t max_len) {
    struct termios orig_termios;
    set_raw_mode(&orig_termios);

    char current_line[MAX_LINE_LEN] = {0};
    int pos                         = 0; // Position du curseur dans buffer
    int len                         = 0; // Longueur totale du buffer
    int h_idx                       = h->count;

    memset(buffer, 0, max_len);
    printf("%s", prompt);
    fflush(stdout);

    while (1) {
        char c;
        if (read(STDIN_FILENO, &c, 1) <= 0) break;

        if (c == 4) { // Ctrl+D (EOF)
            if (len == 0) {
                restore_mode(&orig_termios);
                printf("\n");
                return -1;
            }
            continue;
        }

        if (c == '\n' || c == '\r') {
            buffer[len] = '\0';
            printf("\r\n");
            break;
        } 
        else if (c == 127 || c == 8) { // Backspace (efface à gauche)
            if (pos > 0) {
                memmove(buffer + pos - 1, buffer + pos, len - pos + 1);
                pos--;
                len--;
                refresh_line(prompt, buffer, pos, len);
            }
        } 
        else if (c == 27) { // Séquences d'échappement (Flèches, Suppr)
            char seq[4];
            if (read(STDIN_FILENO, &seq[0], 1) <= 0) continue;
            if (read(STDIN_FILENO, &seq[1], 1) <= 0) continue;

            if (seq[0] == '[') {
                if (seq[1] >= 'A' && seq[1] <= 'D') {
                    switch (seq[1]) {
                        case 'A': // HAUT (Historique précédent)
                            if (h_idx > 0 && h->count > 0) {
                                if (h_idx == h->count) strncpy(current_line, buffer, MAX_LINE_LEN - 1);
                                h_idx--;
                                strncpy(buffer, h->lines[h_idx % MAX_HISTORY], max_len - 1);
                                len = pos = strlen(buffer);
                                refresh_line(prompt, buffer, pos, len);
                            }
                            break;
                        case 'B': // BAS (Historique suivant)
                            if (h_idx < h->count) {
                                h_idx++;
                                if (h_idx == h->count) strncpy(buffer, current_line, max_len - 1);
                                else strncpy(buffer, h->lines[h_idx % MAX_HISTORY], max_len - 1);
                                len = pos = strlen(buffer);
                                refresh_line(prompt, buffer, pos, len);
                            }
                            break;
                        case 'C': // DROITE (Avancer curseur)
                            if (pos < len) {
                                pos++;
                                printf("\033[C");
                                fflush(stdout);
                            }
                            break;
                        case 'D': // GAUCHE (Reculer curseur)
                            if (pos > 0) {
                                pos--;
                                printf("\033[D");
                                fflush(stdout);
                            }
                            break;
                    }
                } 
                else if (seq[1] == '3' && read(STDIN_FILENO, &seq[2], 1) > 0 && seq[2] == '~') { // Touche SUPPR
                    if (pos < len) {
                        memmove(buffer + pos, buffer + pos + 1, len - pos);
                        len--;
                        refresh_line(prompt, buffer, pos, len);
                    }
                }
            }
        } 
        else if (c >= 32 && c <= 126 && len < (int) max_len - 1) {
            // Insertion au milieu ou à la fin
            if (pos < len) {
                memmove(buffer + pos + 1, buffer + pos, len - pos);
            }
            buffer[pos++] = c;
            len++;
            buffer[len] = '\0';
            refresh_line(prompt, buffer, pos, len);
        }
    }

    restore_mode(&orig_termios);
    return len;
}
