#ifndef GLOBAL_H
#define GLOBAL_H
#include <sys/stat.h>


#define __unused __attribute__((unused))

#define TRUE 1
#define FALSE 0
#define MAX(a, b) (a > b ? a : b)
#define MAX_NAME_LEN 256
#define MAX_FILENAME MAX_NAME_LEN

// Port d'écoute par défaut du serveur
#define PORT_ECOUTE_SERVEUR 2121


static inline int exists(char *filename) {
  struct stat st;
  return stat(filename, &st) != -1;
}

static inline void Mkdir(char *dirname) {
  if (! exists(dirname)) {
    mkdir(dirname, 0700);
  }
}

#endif // GLOBAL_H
