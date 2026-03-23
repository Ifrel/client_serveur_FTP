#ifndef GLOBAL_H
#define GLOBAL_H
#include <stdint.h>
#include <sys/stat.h>


#define __unused __attribute__((unused))
#define __packed __attribute__((packed))

#define TRUE 1
#define FALSE 0
#define MAX(a, b) (a > b ? a : b)

// Port d'écoute par défaut du serveur
#define PORT_ECOUTE_SERVEUR 2121


static inline int exists(char *filename) {
  struct stat st;
  return stat(filename, &st) != -1;
}

static inline uint32_t file_size(char *filename) {
  struct stat st;
  if (stat(filename, &st) == 0)
    return (uint32_t) st.st_size;
  return 0;
}

static inline void Mkdir(char *dirname) {
  if (! exists(dirname)) {
    mkdir(dirname, 0700);
  }
}

#endif // GLOBAL_H
